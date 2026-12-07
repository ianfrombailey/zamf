// com.glu.blammo.BlammoRenderer, the java object the native game calls back into, in c++. store, ads, analytics and
// the social plugins are left out on the ports (earn-only shop, no ads, no google or amazon services).
#include "HostJni.h"
#include "PortApp.h"

#include <cstdint>
#include <ctime>
#include <random>
#include <string>

using namespace port::jni;

namespace {

const char* const kRenderer = "com/glu/blammo/BlammoRenderer";

jvalue L_Void()
{
    jvalue value;
    value.j = 0;
    return value;
}

jvalue L_Bool(bool b)
{
    jvalue value;
    value.j = 0;
    value.z = b ? JNI_TRUE : JNI_FALSE;
    return value;
}

jvalue L_Int(jint i)
{
    jvalue value;
    value.j = 0;
    value.i = i;
    return value;
}

jvalue L_String(const std::string& text)
{
    jvalue value;
    value.j = 0;
    value.l = NewString(text.c_str());
    return value;
}

// java's SimpleDateFormat with the default (english) locale for the patterns BlammoRenderer uses.
std::string L_Format(time_t when, const char* pattern)
{
    char text[64];
    struct tm local;
    localtime_r(&when, &local);
    strftime(text, sizeof(text), pattern, &local);
    return text;
}

// the keyboard request (the large screen path: typing goes into the text and back through KeyboardInputMgrChanged).
struct Keyboard {
    bool showing = false;
    std::string text;
    int maxLen = 0;
    jlong manager = 0;
};
Keyboard s_keyboard;

bool s_notificationsEnabled = true;

}

// the native side of the keyboard manager, in bl_keyboardinput.cpp.
extern "C" void Java_com_glu_blammo_BlammoRenderer_KeyboardInputMgrDismiss(JNIEnv* env, jobject obj, jstring text,
    jlong handle);
extern "C" void Java_com_glu_blammo_BlammoRenderer_KeyboardInputMgrChanged(JNIEnv* env, jobject obj, jstring text,
    jlong handle);

static void L_KeyboardChanged()
{
    if (s_keyboard.manager == 0)
        return;
    LocalFrame frame;
    Java_com_glu_blammo_BlammoRenderer_KeyboardInputMgrChanged(Env(), nullptr, NewString(s_keyboard.text.c_str()),
        s_keyboard.manager);
}

namespace port {

void KeyboardType(const std::string& text)
{
    if (!s_keyboard.showing)
        return;
    for (char c : text) {
        if (static_cast<int>(s_keyboard.text.size()) >= s_keyboard.maxLen)
            break;
        s_keyboard.text += c;
    }
    L_KeyboardChanged();
}

void KeyboardBackspace()
{
    if (!s_keyboard.showing)
        return;
    if (s_keyboard.text.size() <= 1)
        s_keyboard.text.clear();
    else
        s_keyboard.text.pop_back();
    L_KeyboardChanged();
}

// enter dismisses, as BlammoRenderer.onKeyDown did.
void KeyboardEnter()
{
    if (!s_keyboard.showing)
        return;
    ShowKeyboard(false);
    s_keyboard.showing = false;
    if (s_keyboard.manager != 0) {
        LocalFrame frame;
        Java_com_glu_blammo_BlammoRenderer_KeyboardInputMgrDismiss(Env(), nullptr,
            NewString(s_keyboard.text.c_str()), s_keyboard.manager);
    }
}

bool KeyboardActive()
{
    return s_keyboard.showing;
}

std::string KeyboardText()
{
    return s_keyboard.text;
}

int KeyboardMaxLength()
{
    return s_keyboard.maxLen;
}

void KeyboardReplace(const std::string& text)
{
    s_keyboard.text.clear();
    if (text.empty())
        L_KeyboardChanged();
    else
        KeyboardType(text);
}

}

PORT_JAVA_METHOD(kRenderer, "swapBuffer", "()V")
{
    port::Present();
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "ShowOSPopup", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V")
{
    port::ShowAlert(Text(static_cast<jstring>(args[0].l)), Text(static_cast<jstring>(args[1].l)),
        Text(static_cast<jstring>(args[2].l)));
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "OS_GetAssetManager", "()Landroid/content/res/AssetManager;")
{
    static jobject s_manager = env->NewGlobalRef(NewObject("android/content/res/AssetManager"));
    jvalue value;
    value.j = 0;
    value.l = s_manager;
    return value;
}

PORT_JAVA_METHOD(kRenderer, "OS_IsNetworkConnected", "()Z")
{
    return L_Bool(true);
}

PORT_JAVA_METHOD(kRenderer, "GetDeviceCountry", "()Ljava/lang/String;")
{
    return L_String(port::Country());
}

PORT_JAVA_METHOD(kRenderer, "getCurrentMarketType", "()I")
{
    return L_Int(0); // Blammo.MARKET_TYPE_GOOGLE
}

// no expansion file (OBB_ENABLED is off), so the pack is data.blpk
PORT_JAVA_METHOD(kRenderer, "getCurrentDownloadFilename", "()Ljava/lang/String;")
{
    return L_String("data.blpk");
}

PORT_JAVA_METHOD(kRenderer, "printCurrentBuildTag", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "printCurrentAPID", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "formatCurrentTime", "(DZZ)Ljava/lang/String;")
{
    double seconds = args[0].d;
    bool fancy = args[1].z != 0;
    bool mmmddy = args[2].z != 0;
    if (seconds <= 0.0)
        return L_String(L_Format(time(nullptr), "%I:%M %p"));
    time_t when = static_cast<time_t>(static_cast<int64_t>(seconds));
    if (fancy) {
        struct tm local;
        localtime_r(&when, &local);
        char day[32];
        snprintf(day, sizeof(day), "%s %d", L_Format(when, "%b").c_str(), local.tm_mday);
        return L_String(std::string(day) + " at " + L_Format(when, "%I:%M %p"));
    }
    if (mmmddy) {
        struct tm local;
        localtime_r(&when, &local);
        char text[48];
        snprintf(text, sizeof(text), "%s %d %d", L_Format(when, "%b").c_str(), local.tm_mday, local.tm_year + 1900);
        return L_String(text);
    }
    return L_String(L_Format(when, "%I:%M %p - %m/%d/%y"));
}

PORT_JAVA_METHOD(kRenderer, "quitGame", "()V")
{
    port::Quit();
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "openUrl", "(Ljava/lang/String;)V")
{
    std::string url = Text(static_cast<jstring>(args[0].l));
    size_t first = url.find_first_not_of(" \t\r\n");
    size_t last = url.find_last_not_of(" \t\r\n");
    url = first == std::string::npos ? std::string() : url.substr(first, last - first + 1);
    if (url.empty() || url == "more_games")
        return L_Void();
    if (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0)
        return L_Void(); // market:// and amzn:// have no target off android
    port::OpenUrl(url);
    return L_Void();
}

// UUID.randomUUID: a version 4 uuid
PORT_JAVA_METHOD(kRenderer, "genUUID", "()Ljava/lang/String;")
{
    std::random_device random;
    uint32_t words[4] = {random(), random(), random(), random()};
    words[1] = (words[1] & 0xffff0fffu) | 0x4000u;
    words[2] = (words[2] & 0x3fffffffu) | 0x80000000u;
    char text[40];
    snprintf(text, sizeof(text), "%08x-%04x-%04x-%04x-%04x%08x", words[0], words[1] >> 16, words[1] & 0xffff,
        words[2] >> 16, words[2] & 0xffff, words[3]);
    return L_String(text);
}

PORT_JAVA_METHOD(kRenderer, "copyStringToClipboard", "(Ljava/lang/String;)V")
{
    port::SetClipboard(Text(static_cast<jstring>(args[0].l)));
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "requestKeyboardInput", "(Ljava/lang/String;IIJLjava/lang/String;)V")
{
    s_keyboard.text = Text(static_cast<jstring>(args[0].l));
    s_keyboard.maxLen = args[2].i;
    s_keyboard.manager = args[3].j;
    s_keyboard.showing = true;
    port::ShowKeyboard(true);
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "dismissKeyboard", "()V")
{
    port::ShowKeyboard(false);
    if (s_keyboard.manager != 0) {
        LocalFrame frame;
        Java_com_glu_blammo_BlammoRenderer_KeyboardInputMgrDismiss(env, nullptr, NewString(s_keyboard.text.c_str()),
            s_keyboard.manager);
    }
    s_keyboard.showing = false;
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "StartSpinner", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "StopSpinner", "()V")
{
    return L_Void();
}

// cloud sync after a save; the ports keep the local save only.
PORT_JAVA_METHOD(kRenderer, "SaveComplete", "(IIII)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "SetAchievementProgress", "(Ljava/lang/String;F)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "isGCConnected", "()Z")
{
    return L_Bool(false);
}

// notifications: the enabled setting is kept; scheduling is not done on the port yet.
PORT_JAVA_METHOD(kRenderer, "clearAllNotifications", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "toggleNotifications", "(Z)V")
{
    s_notificationsEnabled = args[0].z != 0;
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "notificationPrompt", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "notificationsAreEnabled", "()I")
{
    return L_Int(s_notificationsEnabled ? 1 : 0);
}

// store: earn-only on the ports.
PORT_JAVA_METHOD(kRenderer, "canMakePurchases", "()Z")
{
    return L_Bool(false);
}

PORT_JAVA_METHOD(kRenderer, "makePurchase", "(Ljava/lang/String;I)Z")
{
    return L_Bool(false);
}

PORT_JAVA_METHOD(kRenderer, "restorePurchases", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "queryStoreItems", "([Ljava/lang/String;)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "queryStorePrice", "(Ljava/lang/String;)Ljava/lang/String;")
{
    return L_String("");
}

// ads and offer walls: removed on the ports.
PORT_JAVA_METHOD(kRenderer, "isAdColonyVideoAvailable", "(I)Z")
{
    return L_Bool(false);
}

PORT_JAVA_METHOD(kRenderer, "preapreVideos", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "launchVideo", "(ILjava/lang/String;)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "tapjoyShowBannerAd", "(Z)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "ph_openRequest", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "ph_contentRequest", "(Ljava/lang/String;)V")
{
    return L_Void();
}

// analytics: dropped.
PORT_JAVA_METHOD(kRenderer, "logFlurryEvent", "(Ljava/lang/String;Ljava/util/HashMap;)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "mat_logCustomEvent", "(Ljava/lang/String;)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "sessionMLogAction", "(Ljava/lang/String;)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "showSessionMButton", "(Z)V")
{
    return L_Void();
}

// facebook: replaced by the port's friends later; logged out until then.
PORT_JAVA_METHOD(kRenderer, "facebookCreate", "(Ljava/lang/String;)V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "facebookLogin", "()V")
{
    return L_Void();
}

PORT_JAVA_METHOD(kRenderer, "facebookLogout", "()V")
{
    return L_Void();
}
