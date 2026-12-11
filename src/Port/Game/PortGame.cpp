#include "PortGame.h"
#include "PortDev.h"
#include "PortPad.h"
#include "PortSave.h"
#include "HostJni.h"
#include "PortApp.h"
#include "PortNet.h"
#include "PortSocial.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <sys/stat.h>
#include <vector>

using namespace port::jni;

// the natives the java side called, in bl_app.cpp.
extern "C" jint JNI_OnLoad(JavaVM* vm, void* reserved);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppCreate(JNIEnv* env, jobject thiz, jint width, jint height,
    jstring appName, jstring appVersion, jstring deviceId, jstring dataDir, jstring cacheDir, jstring externalCacheDir,
    jstring externalFilesDir, jboolean unused, jstring locale);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppDestroy(JNIEnv* env, jobject thiz);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppUpdate(JNIEnv* env, jobject thiz);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppRender(JNIEnv* env, jobject thiz);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppTouchDown(JNIEnv* env, jobject thiz, jfloat x, jfloat y, jint id,
    jint index);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppTouchUp(JNIEnv* env, jobject thiz, jfloat x, jfloat y, jint id,
    jint index, jint tapCount);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppTouchMove(JNIEnv* env, jobject thiz, jint count,
    jfloatArray xArray, jfloatArray yArray, jintArray idArray);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppPause(JNIEnv* env, jobject thiz);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AppResume(JNIEnv* env, jobject thiz, jboolean a);
extern "C" void Java_com_glu_blammo_BlammoRenderer_AndroidEvent(JNIEnv* env, jobject thiz, jint event);

namespace port::game {

namespace {

const char* const kAppName = "Zombies Ate My Friends";
const char* const kAppVersion = "2.0.0";
// BlammoOpenGLES20SurfaceView.kMaxMsForTouch
const long long kMaxMsForTouch = 300;

enum class TouchType {
    Down,
    Up,
    Move,
};

struct Touch {
    TouchType type;
    float x;
    float y;
    int tapCount;
};

jobject s_renderer;
bool s_created;
int s_width;
int s_height;
unsigned s_frame;
std::vector<Touch> s_pending;
float s_initialX;
float s_initialY;
long long s_downTime;

long long L_NowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// TapjoyGlu.getUserID made one per install; the port keeps one in the files folder.
std::string L_DeviceId()
{
    std::string path = FilesDir() + "/device_id";
    char text[64] = {};
    if (FILE* file = std::fopen(path.c_str(), "rb")) {
        size_t read = std::fread(text, 1, sizeof(text) - 1, file);
        std::fclose(file);
        text[read] = 0;
        if (read > 0)
            return text;
    }
    std::random_device random;
    std::snprintf(text, sizeof(text), "%08x%08x%08x%08x", random(), random(), random(), random());
    if (FILE* file = std::fopen(path.c_str(), "wb")) {
        std::fputs(text, file);
        std::fclose(file);
    }
    return text;
}

// dev aid: ZAMF_TAPS="frame:x:y,..." taps at those frames; "frame:x:y:x2:y2" drags to x2,y2 over 12 frames and
// "frame:B" presses back and "frame:T:text" types text and enter. x and y are in the 1280x768 layout with y down.
void L_ScriptedTaps()
{
    static const char* s_script = getenv("ZAMF_TAPS");
    if (s_script == nullptr)
        return;
    struct Gesture {
        unsigned start;
        float x0, y0, x1, y1;
        unsigned length;
    };
    static Gesture s_active;
    static bool s_busy;
    float scale = std::max(s_width / 1280.0f, s_height / 768.0f);
    if (s_busy) {
        unsigned step = s_frame - s_active.start;
        float t = std::min(1.0f, static_cast<float>(step) / static_cast<float>(s_active.length));
        float x = (s_active.x0 + (s_active.x1 - s_active.x0) * t) * scale;
        float y = (s_active.y0 + (s_active.y1 - s_active.y0) * t) * scale;
        if (step >= s_active.length) {
            // a scripted tap counts as a tap however slow the frames are.
            if (s_active.x1 == s_active.x0 && s_active.y1 == s_active.y0)
                s_downTime = L_NowMs();
            TouchUp(x, y);
            s_busy = false;
        } else if (s_active.x1 != s_active.x0 || s_active.y1 != s_active.y0) {
            TouchMove(x, y);
        }
    }
    const char* entry = s_script;
    while (entry != nullptr && *entry != 0) {
        Gesture g = {};
        unsigned backFrame = 0;
        char backTag = 0;
        if (std::sscanf(entry, "%u:%c", &backFrame, &backTag) == 2 && backTag == 'T') {
            // "frame:T:text" types text (up to the next comma) into the shown keyboard and presses enter.
            if (backFrame == s_frame) {
                const char* text = std::strchr(std::strchr(entry, ':') + 1, ':') + 1;
                const char* end = std::strchr(text, ',');
                std::string typed = end != nullptr ? std::string(text, end) : std::string(text);
                port::KeyboardType(typed);
                port::KeyboardEnter();
                std::fprintf(stderr, "taps: typed '%s' at frame %u\n", typed.c_str(), s_frame);
            }
            entry = std::strchr(entry, ',');
            if (entry != nullptr)
                entry++;
            continue;
        }
        if (std::sscanf(entry, "%u:%c", &backFrame, &backTag) == 2 && backTag == 'B') {
            if (backFrame == s_frame) {
                Key(4);
                std::fprintf(stderr, "taps: back at frame %u\n", s_frame);
            }
            entry = std::strchr(entry, ',');
            if (entry != nullptr)
                entry++;
            continue;
        }
        int read = std::sscanf(entry, "%u:%f:%f:%f:%f", &g.start, &g.x0, &g.y0, &g.x1, &g.y1);
        if (read >= 3 && g.start == s_frame && !s_busy) {
            if (read < 5) {
                g.x1 = g.x0;
                g.y1 = g.y0;
                g.length = 2;
            } else {
                g.length = 12;
            }
            s_active = g;
            s_busy = true;
            TouchDown(g.x0 * scale, g.y0 * scale);
            std::fprintf(stderr, "taps: %s %.0f,%.0f at frame %u\n", read < 5 ? "tap" : "drag", g.x0, g.y0, s_frame);
        }
        entry = std::strchr(entry, ',');
        if (entry != nullptr)
            entry++;
    }
}

}

void Start(const StartInfo& info)
{
    s_width = info.width;
    s_height = info.height;
    mkdir(FilesDir().c_str(), 0755);
    mkdir(CacheDir().c_str(), 0755);
    social::Load();
    // dev aid: ZAMF_DEV_IMPORT_CODE names a file holding a friend code to add at start
    if (const char* path = getenv("ZAMF_DEV_IMPORT_CODE")) {
        std::string code;
        if (FILE* file = std::fopen(path, "rb")) {
            char buffer[4096];
            size_t read;
            while ((read = std::fread(buffer, 1, sizeof(buffer), file)) > 0)
                code.append(buffer, read);
            std::fclose(file);
        }
        std::string name;
        bool ok = social::AddFriendFromCode(code, &name);
        std::fprintf(stderr, "friends: import %s %s\n", ok ? "added" : "failed", name.c_str());
    }
    JNIEnv* env = Env();
    if (!s_created) {
        net::Start();
        JNI_OnLoad(Vm(), nullptr);
        s_renderer = env->NewGlobalRef(NewObject("com/glu/blammo/BlammoRenderer"));
    }
    LocalFrame frame;
    // the external folders are the internal ones, as on a device without external storage
    Java_com_glu_blammo_BlammoRenderer_AppCreate(env, s_renderer, info.width, info.height, NewString(kAppName),
        NewString(kAppVersion), NewString(L_DeviceId().c_str()), NewString(FilesDir().c_str()),
        NewString(CacheDir().c_str()), NewString(CacheDir().c_str()), NewString(FilesDir().c_str()), JNI_TRUE,
        NewString(info.language.c_str()));
    s_created = true;
}

void Frame()
{
    JNIEnv* env = Env();
    L_ScriptedTaps();
    PortDev_Frame();
    // dev aid: ZAMF_DEV_EXPORT_CODE names a file the player's friend code is written to every 300 frames
    if (const char* path = getenv("ZAMF_DEV_EXPORT_CODE")) {
        if (s_frame % 300 == 0) {
            std::string code = social::MakeFriendCode();
            if (!code.empty()) {
                if (FILE* file = std::fopen(path, "wb")) {
                    std::fputs(code.c_str(), file);
                    std::fclose(file);
                }
            }
        }
    }
    s_frame++;
    PumpSound();
    std::vector<Touch> touches;
    touches.swap(s_pending);
    for (const Touch& touch : touches) {
        LocalFrame frame;
        switch (touch.type) {
        case TouchType::Down:
            Java_com_glu_blammo_BlammoRenderer_AppTouchDown(env, s_renderer, touch.x, touch.y, 0, 0);
            break;
        case TouchType::Up:
            Java_com_glu_blammo_BlammoRenderer_AppTouchUp(env, s_renderer, touch.x, touch.y, 0, 0, touch.tapCount);
            break;
        case TouchType::Move: {
            jint id = 0;
            Java_com_glu_blammo_BlammoRenderer_AppTouchMove(env, s_renderer, 1, NewFloatArray(&touch.x, 1),
                NewFloatArray(&touch.y, 1), NewIntArray(&id, 1));
            break;
        }
        }
    }
    PortPad_Frame();
    LocalFrame frame;
    Java_com_glu_blammo_BlammoRenderer_AppUpdate(env, s_renderer);
    Java_com_glu_blammo_BlammoRenderer_AppRender(env, s_renderer);
}

void Pause()
{
    if (!s_created)
        return;
    Java_com_glu_blammo_BlammoRenderer_AndroidEvent(Env(), s_renderer, 100);
    Java_com_glu_blammo_BlammoRenderer_AppPause(Env(), s_renderer);
    PortSave_Wait();
}

void Resume()
{
    if (!s_created)
        return;
    Java_com_glu_blammo_BlammoRenderer_AppResume(Env(), s_renderer, JNI_FALSE);
}

void Destroy()
{
    if (!s_created)
        return;
    Java_com_glu_blammo_BlammoRenderer_AppDestroy(Env(), s_renderer);
    PortSave_Wait();
    s_created = false;
}

void TouchDown(float x, float y)
{
    s_pending.push_back({TouchType::Down, x, y, 0});
    s_initialX = x;
    s_initialY = y;
    s_downTime = L_NowMs();
}

void TouchMove(float x, float y)
{
    s_pending.push_back({TouchType::Move, x, y, 0});
}

// a tap is an up within 300 ms that moved at most 15 pixels from the down.
void TouchUp(float x, float y)
{
    bool wasSwipe = std::fabs(s_initialX - x) > 15.0f || std::fabs(s_initialY - y) > 15.0f;
    bool wasTap = L_NowMs() - s_downTime <= kMaxMsForTouch && !wasSwipe;
    s_pending.push_back({TouchType::Up, x, y, wasTap ? 1 : 0});
}

void LayoutToSurface(float layoutX, float layoutY, float& x, float& y)
{
    float scale = std::max(s_width / 1280.0f, s_height / 768.0f);
    x = layoutX * scale;
    y = s_height - layoutY * scale;
}

void Key(int androidKeyCode)
{
    if (!s_created)
        return;
    Java_com_glu_blammo_BlammoRenderer_AndroidEvent(Env(), s_renderer, androidKeyCode);
}

}
