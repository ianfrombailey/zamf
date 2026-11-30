// no assert names this object; the name follows the BlPlayHaven_ functions between bl_permdata.cpp and
// bl_quests.cpp.
#include "bl_playhaven.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 00121fe8
void BlPlayHaven_RecordGameOpen(void* playhaven)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "ph_openRequest", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
}

// 00122060
void BlPlayHaven_RequestContentForPlacement(void* playhaven, const char* placement)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jstring jplacement = env->NewStringUTF(placement);
    jmethodID method = env->GetMethodID(cls, "ph_contentRequest", "(Ljava/lang/String;)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, jplacement);
    env->DeleteLocalRef(jplacement);
}
