#include "bl_networkstatus.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 0011fc30
void BlNetworkStatus_Free()
{
}

// 0011fc34
int BlNetworkStatus_Init(const char* host)
{
    return 0;
}

// 0011fc40
int BlNetworkStatus_GetConnectionType()
{
    jboolean connected = 0;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "OS_IsNetworkConnected", "()Z");
    connected = env->CallBooleanMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return connected != 0 ? kBlConnectionWifi : kBlConnectionNone;
}
