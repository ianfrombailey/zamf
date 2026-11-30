#include "bl_flurry.h"

#include "jni.h"

#include <cstdio>

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 0010c444
void BlFlurry_Init()
{
}

// 0010c448
void BlFlurry_LogError(const char* id, const char* message)
{
}

// puts one parameter into the map; the original repeats this inline for each of the ten slots.
static void L_PutParam(JNIEnv* env, jobject map, jmethodID put, const char* key, BlFlurryValType type,
    const void* value)
{
    char text[64];
    if (key == nullptr)
        return;
    jstring jkey = env->NewStringUTF(key);
    if (type == kBlFlurryValString) {
        jstring jvalue = env->NewStringUTF(static_cast<const char*>(value));
        env->CallObjectMethod(map, put, jkey, jvalue);
        env->DeleteLocalRef(jvalue);
    } else if (type == kBlFlurryValInt) {
        snprintf(text, sizeof(text), "%d", *static_cast<const int*>(value));
        jstring jvalue = env->NewStringUTF(text);
        env->CallObjectMethod(map, put, jkey, jvalue);
        env->DeleteLocalRef(jvalue);
    } else if (type == kBlFlurryValFloat) {
        snprintf(text, sizeof(text), "%f", static_cast<f64>(*static_cast<const f32*>(value)));
        jstring jvalue = env->NewStringUTF(text);
        env->CallObjectMethod(map, put, jkey, jvalue);
        env->DeleteLocalRef(jvalue);
    }
    env->DeleteLocalRef(jkey);
}

// 0010c454
void BlFlurry_LogEvent(const char* name, const char* key1, BlFlurryValType type1, const void* value1,
    const char* key2, BlFlurryValType type2, const void* value2, const char* key3, BlFlurryValType type3,
    const void* value3, const char* key4, BlFlurryValType type4, const void* value4, const char* key5,
    BlFlurryValType type5, const void* value5, const char* key6, BlFlurryValType type6, const void* value6,
    const char* key7, BlFlurryValType type7, const void* value7, const char* key8, BlFlurryValType type8,
    const void* value8, const char* key9, BlFlurryValType type9, const void* value9, const char* key10,
    BlFlurryValType type10, const void* value10)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID log = env->GetMethodID(cls, "logFlurryEvent", "(Ljava/lang/String;Ljava/util/HashMap;)V");
    jclass mapClass = env->FindClass("java/util/HashMap");
    jint capacity = 7;
    jmethodID init = env->GetMethodID(mapClass, "<init>", "(I)V");
    jobject map = env->NewObject(mapClass, init, capacity);
    jmethodID put = env->GetMethodID(mapClass, "put", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;");
    jstring jname = env->NewStringUTF(name);
    L_PutParam(env, map, put, key1, type1, value1);
    L_PutParam(env, map, put, key2, type2, value2);
    L_PutParam(env, map, put, key3, type3, value3);
    L_PutParam(env, map, put, key4, type4, value4);
    L_PutParam(env, map, put, key5, type5, value5);
    L_PutParam(env, map, put, key6, type6, value6);
    L_PutParam(env, map, put, key7, type7, value7);
    L_PutParam(env, map, put, key8, type8, value8);
    L_PutParam(env, map, put, key9, type9, value9);
    L_PutParam(env, map, put, key10, type10, value10);
    env->CallVoidMethod(s_BlJNI_jobj, log, jname, map);
    env->DeleteLocalRef(jname);
    env->DeleteLocalRef(mapClass);
    env->DeleteLocalRef(map);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}
