#include "bl_mobileapptracking.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 0011e4a8
void BlMobileAppTracking_LogCustomEvent(const char* name)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "mat_logCustomEvent", "(Ljava/lang/String;)V");
    jstring jname = env->NewStringUTF(name);
    env->CallVoidMethod(s_BlJNI_jobj, method, jname);
    env->DeleteLocalRef(jname);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}
