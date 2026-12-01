// no assert names this object; it is the library's first, before bl_func's inlines. the controller is unused.
#include "adcolony.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;
const char* BlGetDeviceID(); // bl_app.cpp

// 000bd30c
void AdColony_Initialize(AdColonyController* controller) {}

// 000bd314
void AdColony_CleanUp() {}

// 000bd318
void AdColony_PlayVideo(AdColonyController* controller, u32 zone)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    if (cls != nullptr) {
        jstring device = env->NewStringUTF(BlGetDeviceID());
        jmethodID method = env->GetMethodID(cls, "launchVideo", "(ILjava/lang/String;)V");
        env->CallVoidMethod(s_BlJNI_jobj, method, zone, device);
        env->DeleteLocalRef(device);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 000bd3f8
void AdColony_PrepareVideos(AdColonyController* controller)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    if (cls != nullptr) {
        // the java method name is misspelt in the original.
        jmethodID method = env->GetMethodID(cls, "preapreVideos", "()V");
        env->CallVoidMethod(s_BlJNI_jobj, method);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 000bd4b4
int AdColony_IsVideoAvailable(AdColonyController* controller, u32 zone)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    int available = 0;
    if (cls != nullptr) {
        jmethodID method = env->GetMethodID(cls, "isAdColonyVideoAvailable", "(I)Z");
        available = env->CallBooleanMethod(s_BlJNI_jobj, method, zone);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return available;
}
