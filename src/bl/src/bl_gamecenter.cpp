#include "bl_gamecenter.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;
// the PlayGameServicesGlu class, a global ref made in JNI_OnLoad
extern jobject gpgs;

// 00403ad0
static char s_displayName[256];
// 00403bd0: "gp_" and the player id
static char s_playerID[256];
// 00403cd0
static BlGameCenterFriendFunc s_friendCallback;
// 00403cd4
static void* s_friendContext;
// 00403cd8
static BlGameCenterEventFunc s_eventCallbacks[8];
// 00403cf8
static u32 s_eventCallbackCount;
// 00403cfc
static void* s_eventContexts[8];
// 00403d1c
static int s_signInStarted;
// 00403d24
static int s_signedIn;
// 00403d28
static int s_checkingSignIn;

static jclass L_Gpgs()
{
    return static_cast<jclass>(gpgs);
}

// 00113d14: no bounds check on the 8 slots, as in the original.
void BlGameCenter_AddGCEventCallback(void* gameCenter, BlGameCenterEventFunc callback, void* context)
{
    s_eventCallbacks[s_eventCallbackCount] = callback;
    s_eventContexts[s_eventCallbackCount] = context;
    s_eventCallbackCount++;
}

// 00113d68: true when game services can be used. the arguments are not used on android.
bool BlGameCenter_Init(const char** a, const char** b, u32 count)
{
    if (BlGetCurrentMarketType() == 1)
        return true;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    int available = -1;
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "IsPlayGameServicesAvailable", "()I");
        if (method != nullptr)
            available = env->CallStaticIntMethod(L_Gpgs(), method);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    s_eventCallbackCount = 0;
    s_displayName[0] = '\0';
    s_playerID[0] = '\0';
    if (s_signInStarted == 0) {
        BlGameCenter_LauchExternalApp(1);
        s_signInStarted = 1;
    }
    return available == 0;
}

// 00113e94
void BlGameCenter_LauchExternalApp()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "SignIn", "()V");
        if (method != nullptr)
            env->CallStaticVoidMethod(L_Gpgs(), method);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 00113f48
void BlGameCenter_LauchExternalApp(int value)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "SignIn", "(Z)V");
        if (method != nullptr)
            env->CallStaticVoidMethod(L_Gpgs(), method, value);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 00113ffc: non-zero when signed in. a call made while another is asking java gets the last answer.
int BlGameCenter_CheckForNeededAuth(void* gameCenter)
{
    // the original converts the time to whole seconds and never uses it
    u32 now = static_cast<u32>(BlSecondsSinceReferenceDate(0));
    (void)now;
    if (BlGetCurrentMarketType() == 1)
        return BlGameCenter_IsGameCircleConnected();
    if (s_checkingSignIn != 0)
        return s_signedIn;
    s_checkingSignIn = 1;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    int signedIn = 0;
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "SignedIn", "()Z");
        if (method != nullptr)
            signedIn = env->CallStaticBooleanMethod(L_Gpgs(), method);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    s_checkingSignIn = 0;
    s_signedIn = signedIn;
    return signedIn;
}

// 00114134: asks java each time; null when not signed in or on gamecircle.
const char* BlGameCenter_GetPlayerIDWithPrefix(void* gameCenter)
{
    if (BlGameCenter_CheckForNeededAuth(nullptr) == 0 || BlGetCurrentMarketType() == 1)
        return nullptr;
    bool attached = false;
    JNIEnv* env;
    jboolean isCopy;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    if (env == nullptr) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        attached = true;
    }
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "GetCurrentPlayerID", "()Ljava/lang/String;");
        if (method != nullptr) {
            jstring result = static_cast<jstring>(env->CallStaticObjectMethod(L_Gpgs(), method));
            if (result != nullptr) {
                const char* chars = env->GetStringUTFChars(result, &isCopy);
                BlStrCpy(s_playerID, "gp_", sizeof(s_playerID));
                BlStrCat(s_playerID, chars, sizeof(s_playerID));
                env->ReleaseStringUTFChars(result, chars);
            }
        }
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return s_playerID;
}

// 00114288: skips the "gp_" prefix; a null id gives 3, as in the original.
const char* BlGameCenter_GetRawPlayerID(void* gameCenter)
{
    return BlGameCenter_GetPlayerIDWithPrefix(gameCenter) + 3;
}

// 001142a0: asked from java once, then cached until BlGameCenter_Init.
const char* BlGameCenter_GetDisplayName(void* gameCenter)
{
    if (BlGameCenter_CheckForNeededAuth(nullptr) == 0 || BlGetCurrentMarketType() == 1)
        return nullptr;
    if (s_displayName[0] != '\0')
        return s_displayName;
    bool attached = false;
    JNIEnv* env;
    jboolean isCopy;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    if (env == nullptr) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        attached = true;
    }
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "GetDisplayName", "()Ljava/lang/String;");
        if (method != nullptr) {
            jstring result = static_cast<jstring>(env->CallStaticObjectMethod(L_Gpgs(), method));
            if (result != nullptr) {
                const char* chars = env->GetStringUTFChars(result, &isCopy);
                BlStrCpy(s_displayName, chars, sizeof(s_displayName));
                env->ReleaseStringUTFChars(result, chars);
            }
        }
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return s_displayName;
}

// 001143f0: java answers later through onNativePeopleLoaded, which calls callback once per friend.
blErrorCode BlGameCenter_GetFriends(void* gameCenter, BlGameCenterFriendFunc callback, void* context)
{
    s_friendCallback = callback;
    s_friendContext = context;
    if (BlGameCenter_CheckForNeededAuth(nullptr) == 0 || BlGetCurrentMarketType() == 1)
        return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "GetPeoplePlayingApp", "()V");
        if (method != nullptr)
            env->CallStaticVoidMethod(L_Gpgs(), method);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return kBlErrorSuccess;
}

// 00114504
int BlGameCenter_IsConnected(void* gameCenter)
{
    return BlGameCenter_CheckForNeededAuth(nullptr);
}

// 00114518: callback gets 0 when not signed in. on gamecircle the renderer is asked and callback is never told of
// success.
void BlGameCenter_SetAchievementProgress(void* gameCenter, const char* name, f32 progress,
    BlGameCenterAchievementFunc callback, void* context)
{
    JNIEnv* env;
    if (BlGetCurrentMarketType() == 1) {
        if (BlGameCenter_IsGameCircleConnected() == 0) {
            if (callback != nullptr)
                callback(0, name, context);
            return;
        }
        s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
        bool attached = env == nullptr;
        if (attached)
            s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        jstring nameString = env->NewStringUTF(name);
        jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
        jmethodID method = env->GetMethodID(rendererClass, "SetAchievementProgress", "(Ljava/lang/String;F)V");
        env->CallVoidMethod(s_BlJNI_jobj, method, nameString, static_cast<f64>(progress));
        env->DeleteLocalRef(nameString);
        if (attached)
            s_pBlJNI_Vm->DetachCurrentThread();
        return;
    }
    if (BlGameCenter_CheckForNeededAuth(nullptr) == 0) {
        if (callback != nullptr)
            callback(0, name, context);
        return;
    }
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "UpdateAchievement", "(Ljava/lang/String;FZ)V");
        jstring nameString = env->NewStringUTF(name);
        env->CallStaticVoidMethod(L_Gpgs(), method, nameString, static_cast<f64>(progress), 0);
        env->DeleteLocalRef(nameString);
        if (callback != nullptr)
            callback(1, name, context);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 00114748
int BlGameCenter_IsGameCircleConnected()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "isGCConnected", "()Z");
    jboolean connected = env->CallBooleanMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return connected;
}

// 00114804
blErrorCode BlGameCenter_LaunchAchievementsTab(void* gameCenter)
{
    JNIEnv* env;
    if (BlGetCurrentMarketType() == 1) {
        s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
        bool attached = env == nullptr;
        if (attached)
            s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        jclass circle = env->FindClass("com/glu/plugins/asocial/AmazonGameCircleGlu");
        if (circle != nullptr) {
            jmethodID method = env->GetStaticMethodID(circle, "ShowAchievementsOverlay", "()V");
            if (method != nullptr)
                env->CallStaticVoidMethod(circle, method);
            env->DeleteLocalRef(circle);
        }
        if (attached)
            s_pBlJNI_Vm->DetachCurrentThread();
        return kBlErrorSuccess;
    }
    if (BlGameCenter_CheckForNeededAuth(nullptr) == 0)
        return kBlErrorBadHandle;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    if (gpgs != nullptr) {
        jmethodID method = env->GetStaticMethodID(L_Gpgs(), "onShowAchievementsRequested", "()V");
        if (method != nullptr)
            env->CallStaticVoidMethod(L_Gpgs(), method);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return kBlErrorSuccess;
}

// 00114998: java's answer to GetPeoplePlayingApp. no friends (or a failed load) gives one call with empty strings.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_ASocialBlammoEnvironment_onNativePeopleLoaded(JNIEnv* callEnv,
    jobject thiz, jboolean ok)
{
    if (!ok) {
        if (s_friendCallback != nullptr)
            s_friendCallback("", "", 0, 0, s_friendContext);
        return;
    }
    bool attached = false;
    JNIEnv* env;
    jboolean isCopy;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    if (env == nullptr) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        attached = true;
    }
    if (gpgs != nullptr) {
        jmethodID countMethod = env->GetStaticMethodID(L_Gpgs(), "GetFriendsCount", "()I");
        jmethodID idMethod = env->GetStaticMethodID(L_Gpgs(), "GetFriendsIDAtIndex", "(I)Ljava/lang/String;");
        jmethodID nameMethod =
            env->GetStaticMethodID(L_Gpgs(), "GetFriendsDisplayNameAtIndex", "(I)Ljava/lang/String;");
        int count = env->CallStaticIntMethod(L_Gpgs(), countMethod);
        if (count < 1) {
            if (s_friendCallback != nullptr)
                s_friendCallback("", "", 0, 0, s_friendContext);
        } else {
            for (int i = 0; i < count; i++) {
                if (s_friendCallback == nullptr)
                    continue;
                const char* id = "";
                const char* name = "";
                jstring idString = static_cast<jstring>(env->CallStaticObjectMethod(L_Gpgs(), idMethod, i));
                jstring nameString = static_cast<jstring>(env->CallStaticObjectMethod(L_Gpgs(), nameMethod, i));
                if (idString != nullptr)
                    id = env->GetStringUTFChars(idString, &isCopy);
                if (nameString != nullptr)
                    name = env->GetStringUTFChars(nameString, &isCopy);
                s_friendCallback(id, name, i, count, s_friendContext);
                if (idString != nullptr)
                    env->ReleaseStringUTFChars(idString, id);
                if (nameString != nullptr)
                    env->ReleaseStringUTFChars(nameString, name);
            }
        }
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 00114c24: tells every event callback, up to the first empty slot.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_ASocialBlammoEnvironment_onNativeConnectToPGS(JNIEnv* env,
    jobject thiz, jboolean connected)
{
    for (u32 i = 0; i < s_eventCallbackCount && s_eventCallbacks[i] != nullptr; i++)
        s_eventCallbacks[i](connected ? kGameCenterEventConnected : kGameCenterEventConnectFailed, s_eventContexts[i],
            nullptr);
}
