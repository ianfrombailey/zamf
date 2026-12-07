// the vita platform layer: vitaGL's screen, the frame loop, the system keyboard and message dialogs, and the platform
// services in PortApp.h.
#include "PortApp.h"
#include "PortGame.h"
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

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

extern "C" {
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

bool L_Exists(const char* path)
{
    SceIoStat info;
    return sceIoGetstat(path, &info) >= 0;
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
    Log("zamf start, eboot of " __DATE__ " " __TIME__);
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    sceIoMkdir(kRoot, 0777);
    L_ReadDevFile();
    setenv("ZAMF_PACKS", (std::string(kRoot) + "/packs").c_str(), 0);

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

    if (!L_Exists("ur0:data/libshacccg.suprx") && !L_Exists("ur0:data/external/libshacccg.suprx"))
        Log("libshacccg.suprx is missing from ur0:data: shaders cannot be compiled");
    LogMemory("before vitaGL");
    vglSetShaderCachePath("ux0:data/shader_cache/ZAMF00001");
    vglInitExtended(0, kScreenWidth, kScreenHeight, 24 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
    LogMemory("after vitaGL");

    if (!L_Exists((AssetsDir() + "/data.blpk").c_str())) {
        L_FatalAlert("The game's files are missing. Copy the APK's assets folder to ux0:data/zamf/assets.");
        sceKernelExitProcess(0);
    }

    port::game::StartInfo info;
    info.width = kScreenWidth;
    info.height = kScreenHeight;
    info.language = Language();
    port::game::Start(info);
    glViewport(0, 0, kScreenWidth, kScreenHeight);
    AddFriendFiles();
    Log("game started");

    unsigned frame = 0;
    unsigned long long lastBeat = sceKernelGetProcessTimeWide();
    unsigned lastBeatFrame = 0;
    while (!s_quit) {
        if (L_Resumed()) {
            Log("resumed");
            port::game::Pause();
            port::game::Resume();
        }
        L_PumpDialogs();
        ReadInput(s_dialog == Dialog::None);
        port::game::Frame();
        DrawPointer();
        Present();
        CountFrame();
        if (frame++ == 0)
            LogMemory("first frame");
        unsigned long long now = sceKernelGetProcessTimeWide();
        if (now - lastBeat >= 10000000) {
            Log("frame %u, %.1f fps, %u draws a frame", frame,
                (frame - lastBeatFrame) * 1000000.0 / static_cast<double>(now - lastBeat),
                TakeDraws() / (frame - lastBeatFrame));
            LogMemory("running");
            SaveFriendCode();
            lastBeat = now;
            lastBeatFrame = frame;
        }
    }
    port::game::Destroy();
    sceKernelExitProcess(0);
    return 0;
}

}
