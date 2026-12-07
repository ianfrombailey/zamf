// the vita platform layer: vitaGL's screen, the frame loop, the system keyboard and message dialogs, and the platform
// services in PortApp.h.
#include "PortApp.h"
#include "PortFrame.h"
#include "PortGame.h"
#include "PortStatus.h"
#include "PortVita.h"

#include <vitaGL.h>

#include <psp2/apputil.h>
#include <psp2/appmgr.h>
#include <psp2/common_dialog.h>
#include <psp2/ime_dialog.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/message_dialog.h>
#include <psp2/power.h>
#include <psp2/rtc.h>
#include <psp2/sysmodule.h>
#include <psp2/system_param.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <mutex>
#include <new>
#include <string>
#include <vector>

extern "C" {
extern GLboolean is_shark_online; // vitaGL's: it has the shader compiler
unsigned int _newlib_heap_size_user = 192 * 1024 * 1024;
unsigned int _pthread_stack_default_user = 512 * 1024;
__attribute__((used, externally_visible)) int sceUserMainThreadStackSize = 4 * 1024 * 1024;
}

using port::vita::kScreenHeight;
using port::vita::kScreenWidth;

namespace {

const char* const kRoot = "ux0:data/zamf";

bool s_quit;

// the system dialogs; one is on screen at a time, over the game.
enum class Dialog {
    None,
    Keyboard,
    Alert,
};
Dialog s_dialog;
bool s_keyboardWanted;
SceWChar16 s_keyboardText[SCE_IME_DIALOG_MAX_TEXT_LENGTH + 1];
SceWChar16 s_keyboardInitial[SCE_IME_DIALOG_MAX_TEXT_LENGTH + 1];

struct Alert {
    std::string title;
    std::string message;
    std::string button;
};
std::mutex s_alertMutex;
std::deque<Alert> s_alerts;

// utf-16 to utf-8 and back, for the keyboard.
std::string L_Utf8(const SceWChar16* text)
{
    std::string out;
    for (; *text != 0; text++) {
        unsigned c = *text;
        if (c >= 0xd800 && c < 0xdc00 && text[1] >= 0xdc00 && text[1] < 0xe000) {
            c = 0x10000 + ((c - 0xd800) << 10) + (text[1] - 0xdc00);
            text++;
        }
        if (c < 0x80) {
            out += static_cast<char>(c);
        } else if (c < 0x800) {
            out += static_cast<char>(0xc0 | c >> 6);
            out += static_cast<char>(0x80 | (c & 0x3f));
        } else if (c < 0x10000) {
            out += static_cast<char>(0xe0 | c >> 12);
            out += static_cast<char>(0x80 | (c >> 6 & 0x3f));
            out += static_cast<char>(0x80 | (c & 0x3f));
        } else {
            out += static_cast<char>(0xf0 | c >> 18);
            out += static_cast<char>(0x80 | (c >> 12 & 0x3f));
            out += static_cast<char>(0x80 | (c >> 6 & 0x3f));
            out += static_cast<char>(0x80 | (c & 0x3f));
        }
    }
    return out;
}

void L_Utf16(const std::string& text, SceWChar16* out, size_t capacity)
{
    size_t count = 0;
    for (size_t i = 0; i < text.size() && count + 2 < capacity;) {
        unsigned char lead = static_cast<unsigned char>(text[i]);
        int extra = lead < 0x80 ? 0 : lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        unsigned c = extra == 0 ? lead : lead & (0x3f >> extra);
        i++;
        for (; extra > 0 && i < text.size(); extra--, i++)
            c = c << 6 | (static_cast<unsigned char>(text[i]) & 0x3f);
        if (c >= 0x10000) {
            c -= 0x10000;
            out[count++] = static_cast<SceWChar16>(0xd800 + (c >> 10));
            c = 0xdc00 + (c & 0x3ff);
        }
        out[count++] = static_cast<SceWChar16>(c);
    }
    out[count] = 0;
}

void L_OpenKeyboard()
{
    L_Utf16(port::KeyboardText(), s_keyboardInitial, SCE_IME_DIALOG_MAX_TEXT_LENGTH + 1);
    memset(s_keyboardText, 0, sizeof(s_keyboardText));
    SceImeDialogParam param;
    sceImeDialogParamInit(&param);
    param.type = SCE_IME_TYPE_DEFAULT;
    param.dialogMode = SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
    param.textBoxMode = SCE_IME_DIALOG_TEXTBOX_MODE_DEFAULT;
    static const SceWChar16 s_title[] = {0};
    param.title = s_title;
    int length = port::KeyboardMaxLength();
    param.maxTextLength = length > 0 && length < SCE_IME_DIALOG_MAX_TEXT_LENGTH
        ? static_cast<SceUInt32>(length) : SCE_IME_DIALOG_MAX_TEXT_LENGTH;
    param.initialText = s_keyboardInitial;
    param.inputTextBuffer = s_keyboardText;
    int result = sceImeDialogInit(&param);
    if (result < 0) {
        port::vita::Log("keyboard: dialog failed (0x%08x)", result);
        s_keyboardWanted = false;
        port::KeyboardEnter();
        return;
    }
    s_dialog = Dialog::Keyboard;
    port::vita::Log("keyboard: open");
}

void L_OpenAlert(const Alert& alert)
{
    std::string text = alert.title.empty() ? alert.message : alert.title + "\n\n" + alert.message;
    SceMsgDialogUserMessageParam message;
    memset(&message, 0, sizeof(message));
    message.buttonType = SCE_MSG_DIALOG_BUTTON_TYPE_OK;
    message.msg = reinterpret_cast<const SceChar8*>(text.c_str());
    SceMsgDialogParam param;
    sceMsgDialogParamInit(&param);
    param.mode = SCE_MSG_DIALOG_MODE_USER_MSG;
    param.userMsgParam = &message;
    int result = sceMsgDialogInit(&param);
    if (result < 0)
        port::vita::Log("alert: dialog failed (0x%08x): %s", result, text.c_str());
    else
        s_dialog = Dialog::Alert;
}

void L_PumpDialogs()
{
    if (s_dialog == Dialog::Keyboard) {
        if (!s_keyboardWanted)
            sceImeDialogAbort();
        if (sceImeDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED)
            return;
        SceImeDialogResult result;
        memset(&result, 0, sizeof(result));
        sceImeDialogGetResult(&result);
        sceImeDialogTerm();
        s_dialog = Dialog::None;
        port::vita::Log("keyboard: closed (result 0x%08x, button %d)", static_cast<unsigned>(result.result),
            static_cast<int>(result.button));
        if (s_keyboardWanted) {
            s_keyboardWanted = false;
            if (result.button == SCE_IME_DIALOG_BUTTON_ENTER)
                port::KeyboardReplace(L_Utf8(s_keyboardText));
            port::KeyboardEnter();
        }
    } else if (s_dialog == Dialog::Alert) {
        if (sceMsgDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED)
            return;
        sceMsgDialogTerm();
        s_dialog = Dialog::None;
    }
    if (s_dialog != Dialog::None)
        return;
    Alert alert;
    {
        std::lock_guard<std::mutex> lock(s_alertMutex);
        if (!s_alerts.empty()) {
            alert = s_alerts.front();
            s_alerts.pop_front();
        }
    }
    if (!alert.message.empty() || !alert.title.empty())
        L_OpenAlert(alert);
    else if (s_keyboardWanted)
        L_OpenKeyboard();
}

// the process clock stands still while the vita sleeps or another application has the screen; the real one does not.
bool L_Resumed()
{
    static int64_t s_lastGap;
    SceRtcTick tick;
    sceRtcGetCurrentTick(&tick);
    int64_t gap = static_cast<int64_t>(tick.tick) - static_cast<int64_t>(sceKernelGetProcessTimeWide());
    bool resumed = s_lastGap != 0 && gap - s_lastGap > 1000000;
    s_lastGap = gap;
    return resumed;
}

// dev aid: each NAME=value line of ux0:data/zamf/dev.txt becomes an environment variable.
void L_ReadDevFile()
{
    FILE* file = fopen((std::string(kRoot) + "/dev.txt").c_str(), "rb");
    if (file == nullptr)
        return;
    std::vector<char> line(64 * 1024);
    while (fgets(line.data(), static_cast<int>(line.size()), file) != nullptr) {
        line[strcspn(line.data(), "\r\n")] = 0;
        char* equals = strchr(line.data(), '=');
        if (equals == nullptr)
            continue;
        *equals = 0;
        setenv(line.data(), equals + 1, 1);
        port::vita::Log("dev: %s=%s", line.data(), equals + 1);
    }
    fclose(file);
}

// how the frames went: a line for each long one and for each new place, and a summary every 10 seconds.
class FrameLog {
public:
    void Frame(unsigned long long gameUs, unsigned long long presentUs)
    {
        unsigned long long now = sceKernelGetProcessTimeWide();
        unsigned long long whole = now - m_last;
        m_last = now;
        m_game += gameUs;
        m_present += presentUs;
        m_worst = std::max(m_worst, whole);
        if (PortFrame_Tick())
            m_ticks++;
        if (whole > 20000)
            m_late++;
        if (m_frame++ == 0)
            port::vita::LogMemory("first frame", true);
        else if (whole > 100000)
            port::vita::Log("slow frame %u: %.0f ms (game %.0f, display %.0f)", m_frame, whole / 1000.0, gameUs / 1000.0,
                presentUs / 1000.0);
        std::string place = port::status::Location();
        if (place != m_place) {
            m_place = place;
            port::vita::Log("place: %s", place.empty() ? "none" : place.c_str());
        }
        if (now - m_start < 10000000)
            return;
        unsigned count = m_frame - m_startFrame;
        double seconds = static_cast<double>(now - m_start) / 1000000.0;
        port::vita::Log("frame %u: %.1f fps, %.1f game ticks a second, game %.1f ms, display wait %.1f ms, worst frame %.0f "
            "ms, %u of %u frames over 20 ms, %u draws a frame", m_frame, count / seconds, m_ticks / seconds,
            static_cast<double>(m_game) / count / 1000.0, static_cast<double>(m_present) / count / 1000.0,
            static_cast<double>(m_worst) / 1000.0, m_late, count, port::vita::TakeDraws() / count);
        // the memory's walk takes a while, so less often
        if (m_summaries++ % 3 == 0)
            port::vita::LogMemory("running", true);
        port::vita::SaveFriendCode();
        m_start = m_last = sceKernelGetProcessTimeWide();
        m_startFrame = m_frame;
        m_game = m_present = m_worst = 0;
        m_ticks = m_late = 0;
    }

private:
    unsigned long long m_start = sceKernelGetProcessTimeWide();
    unsigned long long m_last = m_start;
    unsigned long long m_game = 0;
    unsigned long long m_present = 0;
    unsigned long long m_worst = 0;
    unsigned m_frame = 0;
    unsigned m_startFrame = 0;
    unsigned m_ticks = 0;
    unsigned m_late = 0;
    unsigned m_summaries = 0;
    std::string m_place;
};

// what a first boot can get wrong: the build, the clocks, the player's files.
void L_LogSetup()
{
    SceIoStat info;
    memset(&info, 0, sizeof(info));
    sceIoGetstat("app0:eboot.bin", &info);
    port::vita::Log("eboot %lld bytes; clocks: cpu %d, bus %d, gpu %d, xbar %d MHz", static_cast<long long>(info.st_size),
        scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency(),
        scePowerGetGpuXbarClockFrequency());
    static const struct {
        const char* path;
        long long size; // 0 for any
    } s_files[] = {{"ux0:data/zamf/assets/data.blpk", 39487336}, {"ux0:data/zamf/assets/data_load.blpk", 141124},
        {"ux0:data/zamf/assets/ZAMF_MainTheme.mp3", 492563}, {"app0:packs/suburbs_event_data_new.blpk", 0},
        {"app0:packs/events/suburbs_port.json", 0}, {"ur0:data/libshacccg.suprx", 0},
        {"ur0:tai/NoTrpDrm.suprx", 0}, {"ux0:tai/NoTrpDrm.suprx", 0}, {"ux0:data/zamf/files/serialization_data.sav", 0}};
    for (const auto& file : s_files) {
        memset(&info, 0, sizeof(info));
        if (sceIoGetstat(file.path, &info) < 0)
            port::vita::Log("file: %s is not there", file.path);
        else
            port::vita::Log("file: %s, %lld bytes%s", file.path, static_cast<long long>(info.st_size),
                file.size != 0 && file.size != info.st_size ? ", the WRONG SIZE" : "");
    }
}

// the lines of taiHEN's configs that load the trophy plugin.
void L_LogPlugin()
{
    for (const char* path : {"ux0:tai/config.txt", "ur0:tai/config.txt"}) {
        FILE* file = fopen(path, "rb");
        port::vita::Log("plugins: %s is %s", path, file != nullptr ? "there" : "not there");
        if (file == nullptr)
            continue;
        char line[256];
        std::string section = "(none)";
        while (fgets(line, sizeof(line), file) != nullptr) {
            line[strcspn(line, "\r\n")] = 0;
            if (line[0] == '*')
                section = line;
            if (strcasestr(line, "notrpdrm") != nullptr) {
                const char* start = line + strspn(line, "# \t");
                SceIoStat info;
                port::vita::Log("plugins: under %s: \"%s\", a file that is %s", section.c_str(), line,
                    sceIoGetstat(start, &info) >= 0 ? "there" : "NOT there");
            }
        }
        fclose(file);
    }
}

// a message and nothing else, until its button is pressed.
void L_FatalAlert(const std::string& message)
{
    port::vita::Log("fatal: %s", message.c_str());
    port::ShowAlert("", message, "OK");
    do {
        L_PumpDialogs();
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        vglSwapBuffers(GL_TRUE);
    } while (s_dialog != Dialog::None);
}

}

namespace port {

std::string AssetsDir()
{
    return std::string(kRoot) + "/assets";
}

std::string FilesDir()
{
    return std::string(kRoot) + "/files";
}

std::string CacheDir()
{
    return std::string(kRoot) + "/cache";
}

std::string Language()
{
    int language = SCE_SYSTEM_PARAM_LANG_ENGLISH_US;
    sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &language);
    switch (language) {
    case SCE_SYSTEM_PARAM_LANG_JAPANESE:
        return "ja";
    case SCE_SYSTEM_PARAM_LANG_FRENCH:
        return "fr";
    case SCE_SYSTEM_PARAM_LANG_SPANISH:
        return "es";
    case SCE_SYSTEM_PARAM_LANG_GERMAN:
        return "de";
    case SCE_SYSTEM_PARAM_LANG_ITALIAN:
        return "it";
    case SCE_SYSTEM_PARAM_LANG_DUTCH:
        return "nl";
    case SCE_SYSTEM_PARAM_LANG_PORTUGUESE_PT:
    case SCE_SYSTEM_PARAM_LANG_PORTUGUESE_BR:
        return "pt";
    case SCE_SYSTEM_PARAM_LANG_RUSSIAN:
        return "ru";
    case SCE_SYSTEM_PARAM_LANG_KOREAN:
        return "ko";
    case SCE_SYSTEM_PARAM_LANG_CHINESE_T:
        return "zh-Hant";
    case SCE_SYSTEM_PARAM_LANG_CHINESE_S:
        return "zh-Hans";
    default:
        return "en";
    }
}

// the vita has no country setting an application can read.
std::string Country()
{
    return "US";
}

void Present()
{
    vglSwapBuffers(s_dialog != Dialog::None ? GL_TRUE : GL_FALSE);
}

// any thread; shown from the frame loop.
void ShowAlert(const std::string& title, const std::string& message, const std::string& button)
{
    std::lock_guard<std::mutex> lock(s_alertMutex);
    s_alerts.push_back({title, message, button});
}

void OpenUrl(const std::string& url)
{
    sceAppMgrLaunchAppByUri(0xfffff, ("webmodal: " + url).c_str());
}

// the vita has no clipboard an application can write.
void SetClipboard(const std::string& text)
{
}

void Quit()
{
    s_quit = true;
}

void ShowKeyboard(bool visible)
{
    s_keyboardWanted = visible;
}

}

namespace port::vita {

int Run()
{
    Log("zamf start, VitaApp.cpp of " __DATE__ " " __TIME__);
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    sceIoMkdir(kRoot, 0777);
    std::set_terminate([] {
        Log("terminate: an exception nobody caught");
        FlushLog();
        abort();
    });
    std::set_new_handler([] {
        Log("out of memory");
        LogMemory("out of memory", true);
        FlushLog();
        abort();
    });
    L_LogSetup();
    L_ReadDevFile();
    setenv("ZAMF_ERRORS", "1", 0);
    setenv("ZAMF_PACKS", "app0:packs", 0);

    SceAppUtilInitParam init;
    SceAppUtilBootParam boot;
    memset(&init, 0, sizeof(init));
    memset(&boot, 0, sizeof(boot));
    sceAppUtilInit(&init, &boot);
    SceCommonDialogConfigParam dialogs;
    sceCommonDialogConfigParamInit(&dialogs);
    sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, reinterpret_cast<int*>(&dialogs.language));
    sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON, reinterpret_cast<int*>(&dialogs.enterButtonAssign));
    sceCommonDialogSetConfigParam(&dialogs);

    StartInput();

    LogMemory("before vitaGL", false);
    vglSetShaderCachePath("app0:shaders"); // every shader, compiled
    vglInitExtended(0, kScreenWidth, kScreenHeight, 24 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
    LogMemory("after vitaGL", true);
    // vitaGL turns shaders away without the compiler, even ones it would find compiled
    if (!is_shark_online) {
        Log("no shader compiler; using the shipped shaders only");
        is_shark_online = GL_TRUE;
    }

    std::string problem = InstallGame();
    if (!problem.empty()) {
        L_FatalAlert(problem);
        FlushLog();
        sceKernelExitProcess(0);
    }

    L_LogPlugin();
    StartTrophies();
    port::game::StartInfo info;
    info.width = kScreenWidth;
    info.height = kScreenHeight;
    info.language = Language();
    port::game::Start(info);
    glViewport(0, 0, kScreenWidth, kScreenHeight);
    AddFriendFiles();
    Log("game started");

    FrameLog log;
    while (!s_quit) {
        if (L_Resumed()) {
            Log("resumed from sleep or the home screen");
            port::game::Pause();
            port::game::Resume();
        }
        L_PumpDialogs();
        ReadInput(s_dialog == Dialog::None);
        unsigned long long start = sceKernelGetProcessTimeWide();
        port::game::Frame();
        UpdateTrophies();
        DrawPointer();
        unsigned long long drawn = sceKernelGetProcessTimeWide();
        Present();
        CountFrame();
        log.Frame(drawn - start, sceKernelGetProcessTimeWide() - drawn);
    }
    Log("quit");
    port::game::Destroy();
    Log("game closed");
    FlushLog();
    sceKernelExitProcess(0);
    return 0;
}

}
