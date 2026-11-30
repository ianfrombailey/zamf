// no assert names this object; the name follows the BlSessionM_ functions between bl_serializer.cpp and
// bl_socket.cpp.
#include "bl_sessionm.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 001341c4
void BlSessionM_LogAction(const char* action)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    if (cls != nullptr) {
        jmethodID method = env->GetMethodID(cls, "sessionMLogAction", "(Ljava/lang/String;)V");
        jstring jaction = env->NewStringUTF(action);
        env->CallVoidMethod(s_BlJNI_jobj, method, jaction);
        env->DeleteLocalRef(jaction);
        env->DeleteLocalRef(cls);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 001342a4: the int goes to java as the boolean unchanged.
void BlSessionM_ShowButton(int show)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    if (cls != nullptr) {
        jmethodID method = env->GetMethodID(cls, "showSessionMButton", "(Z)V");
        env->CallVoidMethod(s_BlJNI_jobj, method, show);
        env->DeleteLocalRef(cls);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}
