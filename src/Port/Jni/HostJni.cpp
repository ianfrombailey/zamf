#include "HostJni.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <set>

namespace port::jni {

namespace {

struct Method {
    std::string className;
    std::string name;
    std::string signature;
    Handler handler = nullptr;
    bool warned = false;
};

struct Registry {
    std::recursive_mutex mutex;
    std::set<std::string> declared;
    std::map<std::string, Ref*> classes;
    std::map<std::string, Method*> methods; // "class.name signature"
};

Registry& L_Registry()
{
    static Registry registry;
    return registry;
}

std::string L_Key(const std::string& className, const char* name, const char* signature)
{
    return className + "." + name + " " + signature;
}

// local references live in frames per thread; the base frame is never popped.
thread_local std::vector<std::vector<Ref*>> t_frames(1);

Ref* L_NewLocal(Kind kind, const std::string& className)
{
    Ref* ref = new Ref();
    ref->kind = kind;
    ref->className = className;
    t_frames.back().push_back(ref);
    return ref;
}

void L_Forget(Ref* ref)
{
    for (auto frame = t_frames.rbegin(); frame != t_frames.rend(); ++frame) {
        for (auto it = frame->begin(); it != frame->end(); ++it) {
            if (*it == ref) {
                frame->erase(it);
                return;
            }
        }
    }
}

bool L_IsLocal(Ref* ref)
{
    for (auto& frame : t_frames)
        for (Ref* local : frame)
            if (local == ref)
                return true;
    return false;
}

Ref* L_Class(const std::string& name)
{
    Registry& registry = L_Registry();
    std::lock_guard<std::recursive_mutex> lock(registry.mutex);
    auto it = registry.classes.find(name);
    if (it != registry.classes.end())
        return it->second;
    Ref* ref = new Ref();
    ref->kind = Kind::Class;
    ref->global = true;
    ref->className = name;
    registry.classes[name] = ref;
    return ref;
}

Method* L_Method(const std::string& className, const char* name, const char* signature)
{
    Registry& registry = L_Registry();
    std::lock_guard<std::recursive_mutex> lock(registry.mutex);
    std::string key = L_Key(className, name, signature);
    auto it = registry.methods.find(key);
    if (it != registry.methods.end())
        return it->second;
    Method* method = new Method();
    method->className = className;
    method->name = name;
    method->signature = signature;
    registry.methods[key] = method;
    return method;
}

// reads va_list arguments by the signature's parameter types.
std::vector<jvalue> L_Args(const std::string& signature, va_list args)
{
    std::vector<jvalue> values;
    size_t i = 1;
    while (i < signature.size() && signature[i] != ')') {
        jvalue value;
        std::memset(&value, 0, sizeof(value));
        char type = signature[i];
        switch (type) {
        case 'Z':
            value.z = static_cast<jboolean>(va_arg(args, int));
            i++;
            break;
        case 'B':
            value.b = static_cast<jbyte>(va_arg(args, int));
            i++;
            break;
        case 'C':
            value.c = static_cast<jchar>(va_arg(args, int));
            i++;
            break;
        case 'S':
            value.s = static_cast<jshort>(va_arg(args, int));
            i++;
            break;
        case 'I':
            value.i = va_arg(args, jint);
            i++;
            break;
        case 'J':
            value.j = va_arg(args, jlong);
            i++;
            break;
        case 'F':
            value.f = static_cast<jfloat>(va_arg(args, double));
            i++;
            break;
        case 'D':
            value.d = va_arg(args, double);
            i++;
            break;
        default:
            value.l = va_arg(args, jobject);
            while (signature[i] == '[')
                i++;
            if (signature[i] == 'L')
                i = signature.find(';', i);
            i++;
            break;
        }
        values.push_back(value);
    }
    return values;
}

jvalue L_Invoke(JNIEnv* env, jobject self, jmethodID id, va_list args)
{
    Method* method = reinterpret_cast<Method*>(id);
    jvalue result;
    std::memset(&result, 0, sizeof(result));
    if (method == nullptr)
        return result;
    std::vector<jvalue> values = L_Args(method->signature, args);
    if (method->handler == nullptr) {
        if (!method->warned) {
            std::fprintf(stderr, "jni: no handler for %s.%s %s\n", method->className.c_str(), method->name.c_str(),
                method->signature.c_str());
            method->warned = true;
        }
        return result;
    }
    return method->handler(env, self, values.data());
}

// the function table
jint L_GetVersion(JNIEnv*)
{
    return 0x10004;
}

jclass L_FindClass(JNIEnv*, const char* name)
{
    Registry& registry = L_Registry();
    std::lock_guard<std::recursive_mutex> lock(registry.mutex);
    if (registry.declared.count(name) == 0) {
        std::fprintf(stderr, "jni: class %s is not present\n", name);
        return nullptr;
    }
    return reinterpret_cast<jclass>(L_Class(name));
}

jint L_PushLocalFrame(JNIEnv*, jint)
{
    t_frames.emplace_back();
    return JNI_OK;
}

jobject L_PopLocalFrame(JNIEnv*, jobject result)
{
    Ref* keep = ToRef(result);
    if (t_frames.size() > 1) {
        std::vector<Ref*> frame = std::move(t_frames.back());
        t_frames.pop_back();
        for (Ref* ref : frame) {
            if (ref == keep)
                t_frames.back().push_back(ref);
            else
                delete ref;
        }
    }
    return result;
}

jobject L_NewGlobalRef(JNIEnv*, jobject object)
{
    Ref* ref = ToRef(object);
    if (ref == nullptr)
        return nullptr;
    if (ref->kind != Kind::Class && !ref->global) {
        L_Forget(ref);
        ref->global = true;
    }
    return object;
}

void L_DeleteGlobalRef(JNIEnv*, jobject object)
{
    Ref* ref = ToRef(object);
    if (ref != nullptr && ref->kind != Kind::Class && ref->global)
        delete ref;
}

void L_DeleteLocalRef(JNIEnv*, jobject object)
{
    Ref* ref = ToRef(object);
    if (ref == nullptr || ref->kind == Kind::Class || ref->global)
        return;
    if (L_IsLocal(ref)) {
        L_Forget(ref);
        delete ref;
    }
}

jclass L_GetObjectClass(JNIEnv*, jobject object)
{
    Ref* ref = ToRef(object);
    if (ref == nullptr)
        return nullptr;
    if (ref->kind == Kind::Class)
        return reinterpret_cast<jclass>(L_Class("java/lang/Class"));
    return reinterpret_cast<jclass>(L_Class(ref->className));
}

jmethodID L_GetMethodID(JNIEnv*, jclass clazz, const char* name, const char* signature)
{
    Ref* ref = ToRef(clazz);
    if (ref == nullptr)
        return nullptr;
    return reinterpret_cast<jmethodID>(L_Method(ref->className, name, signature));
}

jobject L_NewObjectV(JNIEnv* env, jclass clazz, jmethodID id, va_list args)
{
    Ref* classRef = ToRef(clazz);
    if (classRef == nullptr)
        return nullptr;
    Ref* object = L_NewLocal(Kind::Object, classRef->className);
    L_Invoke(env, object, id, args);
    return object;
}

jobject L_CallObjectMethodV(JNIEnv* env, jobject self, jmethodID id, va_list args)
{
    return L_Invoke(env, self, id, args).l;
}

jboolean L_CallBooleanMethodV(JNIEnv* env, jobject self, jmethodID id, va_list args)
{
    return L_Invoke(env, self, id, args).z;
}

jint L_CallIntMethodV(JNIEnv* env, jobject self, jmethodID id, va_list args)
{
    return L_Invoke(env, self, id, args).i;
}

void L_CallVoidMethodV(JNIEnv* env, jobject self, jmethodID id, va_list args)
{
    L_Invoke(env, self, id, args);
}

jobject L_CallStaticObjectMethodV(JNIEnv* env, jclass, jmethodID id, va_list args)
{
    return L_Invoke(env, nullptr, id, args).l;
}

jboolean L_CallStaticBooleanMethodV(JNIEnv* env, jclass, jmethodID id, va_list args)
{
    return L_Invoke(env, nullptr, id, args).z;
}

jint L_CallStaticIntMethodV(JNIEnv* env, jclass, jmethodID id, va_list args)
{
    return L_Invoke(env, nullptr, id, args).i;
}

void L_CallStaticVoidMethodV(JNIEnv* env, jclass, jmethodID id, va_list args)
{
    L_Invoke(env, nullptr, id, args);
}

jstring L_NewStringUTF(JNIEnv*, const char* bytes)
{
    if (bytes == nullptr)
        return nullptr;
    return NewString(bytes);
}

const char* L_GetStringUTFChars(JNIEnv*, jstring string, jboolean* isCopy)
{
    if (isCopy != nullptr)
        *isCopy = JNI_FALSE;
    Ref* ref = ToRef(string);
    return ref != nullptr ? ref->text.c_str() : nullptr;
}

void L_ReleaseStringUTFChars(JNIEnv*, jstring, const char*)
{
}

jsize L_GetArrayLength(JNIEnv*, jarray array)
{
    Ref* ref = ToRef(array);
    if (ref == nullptr)
        return 0;
    switch (ref->kind) {
    case Kind::ObjectArray:
        return static_cast<jsize>(ref->objects.size());
    case Kind::IntArray:
        return static_cast<jsize>(ref->ints.size());
    case Kind::FloatArray:
        return static_cast<jsize>(ref->floats.size());
    default:
        return 0;
    }
}

jobjectArray L_NewObjectArray(JNIEnv*, jsize length, jclass elementClass, jobject initial)
{
    Ref* classRef = ToRef(elementClass);
    Ref* ref = L_NewLocal(Kind::ObjectArray, "[L" + (classRef != nullptr ? classRef->className : "") + ";");
    ref->objects.assign(static_cast<size_t>(length), initial);
    return reinterpret_cast<jobjectArray>(ref);
}

jobject L_GetObjectArrayElement(JNIEnv*, jobjectArray array, jsize index)
{
    Ref* ref = ToRef(array);
    if (ref == nullptr || index < 0 || static_cast<size_t>(index) >= ref->objects.size())
        return nullptr;
    return ref->objects[static_cast<size_t>(index)];
}

void L_SetObjectArrayElement(JNIEnv*, jobjectArray array, jsize index, jobject value)
{
    Ref* ref = ToRef(array);
    if (ref == nullptr || index < 0 || static_cast<size_t>(index) >= ref->objects.size())
        return;
    ref->objects[static_cast<size_t>(index)] = value;
}

jint* L_GetIntArrayElements(JNIEnv*, jintArray array, jboolean* isCopy)
{
    if (isCopy != nullptr)
        *isCopy = JNI_FALSE;
    Ref* ref = ToRef(array);
    return ref != nullptr ? ref->ints.data() : nullptr;
}

jfloat* L_GetFloatArrayElements(JNIEnv*, jfloatArray array, jboolean* isCopy)
{
    if (isCopy != nullptr)
        *isCopy = JNI_FALSE;
    Ref* ref = ToRef(array);
    return ref != nullptr ? ref->floats.data() : nullptr;
}

void L_ReleaseIntArrayElements(JNIEnv*, jintArray, jint*, jint)
{
}

void L_ReleaseFloatArrayElements(JNIEnv*, jfloatArray, jfloat*, jint)
{
}

jboolean L_ExceptionCheck(JNIEnv*)
{
    return JNI_FALSE;
}

void L_ExceptionClear(JNIEnv*)
{
}

JNINativeInterface L_MakeTable()
{
    JNINativeInterface table;
    std::memset(&table, 0, sizeof(table));
    table.GetVersion = L_GetVersion;
    table.FindClass = L_FindClass;
    table.ExceptionClear = L_ExceptionClear;
    table.PushLocalFrame = L_PushLocalFrame;
    table.PopLocalFrame = L_PopLocalFrame;
    table.NewGlobalRef = L_NewGlobalRef;
    table.DeleteGlobalRef = L_DeleteGlobalRef;
    table.DeleteLocalRef = L_DeleteLocalRef;
    table.NewObjectV = L_NewObjectV;
    table.GetObjectClass = L_GetObjectClass;
    table.GetMethodID = L_GetMethodID;
    table.CallObjectMethodV = L_CallObjectMethodV;
    table.CallBooleanMethodV = L_CallBooleanMethodV;
    table.CallIntMethodV = L_CallIntMethodV;
    table.CallVoidMethodV = L_CallVoidMethodV;
    table.GetStaticMethodID = L_GetMethodID;
    table.CallStaticObjectMethodV = L_CallStaticObjectMethodV;
    table.CallStaticBooleanMethodV = L_CallStaticBooleanMethodV;
    table.CallStaticIntMethodV = L_CallStaticIntMethodV;
    table.CallStaticVoidMethodV = L_CallStaticVoidMethodV;
    table.NewStringUTF = L_NewStringUTF;
    table.GetStringUTFChars = L_GetStringUTFChars;
    table.ReleaseStringUTFChars = L_ReleaseStringUTFChars;
    table.GetArrayLength = L_GetArrayLength;
    table.NewObjectArray = L_NewObjectArray;
    table.GetObjectArrayElement = L_GetObjectArrayElement;
    table.SetObjectArrayElement = L_SetObjectArrayElement;
    table.GetIntArrayElements = L_GetIntArrayElements;
    table.GetFloatArrayElements = L_GetFloatArrayElements;
    table.ReleaseIntArrayElements = L_ReleaseIntArrayElements;
    table.ReleaseFloatArrayElements = L_ReleaseFloatArrayElements;
    table.ExceptionCheck = L_ExceptionCheck;
    return table;
}

const JNINativeInterface s_table = L_MakeTable();
JNIEnv s_env = {&s_table};

jint L_DestroyJavaVM(JavaVM*)
{
    return JNI_OK;
}

jint L_AttachCurrentThread(JavaVM*, JNIEnv** env, void*)
{
    *env = &s_env;
    return JNI_OK;
}

jint L_DetachCurrentThread(JavaVM*)
{
    return JNI_OK;
}

jint L_GetEnv(JavaVM*, void** env, jint)
{
    *env = &s_env;
    return JNI_OK;
}

JNIInvokeInterface L_MakeInvoke()
{
    JNIInvokeInterface invoke;
    std::memset(&invoke, 0, sizeof(invoke));
    invoke.DestroyJavaVM = L_DestroyJavaVM;
    invoke.AttachCurrentThread = L_AttachCurrentThread;
    invoke.DetachCurrentThread = L_DetachCurrentThread;
    invoke.GetEnv = L_GetEnv;
    invoke.AttachCurrentThreadAsDaemon = L_AttachCurrentThread;
    return invoke;
}

const JNIInvokeInterface s_invoke = L_MakeInvoke();
JavaVM s_vm = {&s_invoke};

}

JavaVM* Vm()
{
    return &s_vm;
}

JNIEnv* Env()
{
    return &s_env;
}

void DeclareClass(const char* className)
{
    Registry& registry = L_Registry();
    std::lock_guard<std::recursive_mutex> lock(registry.mutex);
    registry.declared.insert(className);
}

void Register(const char* className, const char* name, const char* signature, Handler handler)
{
    DeclareClass(className);
    L_Method(className, name, signature)->handler = handler;
}

Ref* ToRef(jobject object)
{
    return static_cast<Ref*>(object);
}

jobject NewObject(const char* className)
{
    return L_NewLocal(Kind::Object, className);
}

jstring NewString(const char* text)
{
    Ref* ref = L_NewLocal(Kind::String, "java/lang/String");
    ref->text = text;
    return reinterpret_cast<jstring>(ref);
}

jfloatArray NewFloatArray(const jfloat* values, jsize count)
{
    Ref* ref = L_NewLocal(Kind::FloatArray, "[F");
    ref->floats.assign(values, values + count);
    return reinterpret_cast<jfloatArray>(ref);
}

jintArray NewIntArray(const jint* values, jsize count)
{
    Ref* ref = L_NewLocal(Kind::IntArray, "[I");
    ref->ints.assign(values, values + count);
    return reinterpret_cast<jintArray>(ref);
}

std::string Text(jstring string)
{
    Ref* ref = ToRef(string);
    return ref != nullptr ? ref->text : std::string();
}

LocalFrame::LocalFrame()
{
    t_frames.emplace_back();
}

LocalFrame::~LocalFrame()
{
    L_PopLocalFrame(&s_env, nullptr);
}

}
