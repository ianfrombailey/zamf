// the port's stand-in for the java vm: a jni function table whose java methods are c++ handlers. the game's jni
// code runs unchanged against it.
#pragma once

#include "jni.h"

#include <string>
#include <vector>

namespace port::jni {

enum class Kind {
    Class,
    Object,
    String,
    ObjectArray,
    IntArray,
    FloatArray,
};

// every jobject the host hands out points at one of these.
struct Ref : _jobject {
    Kind kind = Kind::Object;
    bool global = false;
    std::string className;
    std::string text;
    std::vector<jobject> objects;
    std::vector<jint> ints;
    std::vector<jfloat> floats;
    std::vector<std::pair<std::string, std::string>> entries; // java.util.HashMap, as strings
};

// a java method in c++. self is the object (null for statics), args follow the signature.
using Handler = jvalue (*)(JNIEnv* env, jobject self, const jvalue* args);

JavaVM* Vm();
JNIEnv* Env();

// makes the class known to FindClass; classes never declared are missing, as an absent plugin is on android.
void DeclareClass(const char* className);
void Register(const char* className, const char* name, const char* signature, Handler handler);

Ref* ToRef(jobject object);
jobject NewObject(const char* className);
jstring NewString(const char* text);
jfloatArray NewFloatArray(const jfloat* values, jsize count);
jintArray NewIntArray(const jint* values, jsize count);
// the text of a jstring, empty for null.
std::string Text(jstring string);

// a local reference frame for calls into the game, freeing what the game left behind.
struct LocalFrame {
    LocalFrame();
    ~LocalFrame();
};

}

#define PORT_JNI_CAT2(a, b) a##b
#define PORT_JNI_CAT(a, b) PORT_JNI_CAT2(a, b)
// registers a handler at static init: PORT_JAVA_METHOD("com/glu/blammo/BlammoRenderer", "swapBuffer", "()V") { ... }
#define PORT_JAVA_METHOD(className, name, signature)                                                              \
    static jvalue PORT_JNI_CAT(L_Java_, __LINE__)(JNIEnv * env, jobject self, const jvalue * args);              \
    static const bool PORT_JNI_CAT(s_javaReg_, __LINE__) =                                                          \
        (::port::jni::Register(className, name, signature, PORT_JNI_CAT(L_Java_, __LINE__)), true);              \
    static jvalue PORT_JNI_CAT(L_Java_, __LINE__)([[maybe_unused]] JNIEnv * env, [[maybe_unused]] jobject self, \
        [[maybe_unused]] const jvalue * args)
