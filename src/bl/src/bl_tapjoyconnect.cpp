// no assert in this object names its file; the name follows the BlTapjoyConnect_ functions, which sit between
// bl_stringtable.cpp and bl_text_manager.cpp.
#include "bl_tapjoyconnect.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// calls a java method that takes one string. these never attach the thread.
static void L_CallWithString(const char* method, const char* text)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID id = env->GetMethodID(cls, method, "(Ljava/lang/String;)V");
    jstring jtext = env->NewStringUTF(text);
    env->CallVoidMethod(s_BlJNI_jobj, id, jtext);
    env->DeleteLocalRef(jtext);
}

// 0013da40
void BlTapjoyConnect_SetUserId(void* tapjoy, const char* id)
{
    L_CallWithString("tapjoySetUserId", id);
}

// 0013dad4: only the string reaches java.
void BlTapjoyConnect_ShowOffers(void* tapjoy, u32 a, u32 b, const char* currency)
{
    L_CallWithString("tapjoyShowOffers", currency);
}

// 0013db6c
void BlTapjoyConnect_ActionComplete(const char* action)
{
    L_CallWithString("tapjoyActionComplete", action);
}

// 0013dbfc
int BlTapjoyConnect_Destroy(void* tapjoy)
{
    return 0;
}

// 0013dc08
void BlTapjoyConnect_ShowBannerAd(int show)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "tapjoyShowBannerAd", "(Z)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, static_cast<jboolean>(show > 0));
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// calls a java method with no arguments, attaching the thread when needed.
static void L_CallAttached(const char* method)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID id = env->GetMethodID(cls, method, "()V");
    env->CallVoidMethod(s_BlJNI_jobj, id);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 0013dcc4
void BlTapjoyConnect_TriggerFeaturedInstall()
{
    L_CallAttached("tapjoyTriggerFeaturedInstall");
}

// 0013dd78
void BlTapjoyConnect_ShowFeaturedInstallAd()
{
    L_CallAttached("showFeaturedInstallAd");
}
