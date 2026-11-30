#include "bl_notifications.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 0011fd10
u32 BlReferenceDateToSince1970(f64 seconds)
{
    return static_cast<u32>(seconds + 978307200.0);
}

// 0011fd40
void BlNotifications_ClearAllNotifications()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "clearAllNotifications", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 0011fdf4
void BlNotifications_CancelNotification(u32 id)
{
}

// 0011fdfc: the date is seconds since 2001. the strings and numbers go to java in order.
blErrorCode BlNotifications_ScheduleNotification(f64 date, const char* a, const char* b, const char* c, u32 d,
                                                 u32 e)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jstring ja = env->NewStringUTF(a);
    jstring jb = env->NewStringUTF(b);
    jstring jc = env->NewStringUTF(c);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "scheduleNotification",
                                        "(JLjava/lang/String;Ljava/lang/String;Ljava/lang/String;II)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, static_cast<jlong>(BlReferenceDateToSince1970(date)), ja, jb, jc,
                        static_cast<jint>(d), static_cast<jint>(e));
    env->DeleteLocalRef(jc);
    env->DeleteLocalRef(jb);
    env->DeleteLocalRef(ja);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return kBlErrorSuccess;
}

// 0011ff48
void BlNotifications_ToggleNotifications(int enable)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "toggleNotifications", "(Z)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, static_cast<jboolean>(enable > 0));
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 00120004
void BlNotifications_ShowPromptIfFirstLaunch()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "notificationPrompt", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 001200b8: no attach here.
int BlNotifications_IsEnabled()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "notificationsAreEnabled", "()I");
    return env->CallIntMethod(s_BlJNI_jobj, method);
}
