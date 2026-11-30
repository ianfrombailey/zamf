// the android ndk's jni.h (r8 era) as the game was built against it: c++ object types, the function table and the
// _JNIEnv wrappers the library has out of line. the table order is the jni spec's; the host port fills the table.
#pragma once

#include <cstdarg>
#include <cstdint>

typedef uint8_t jboolean;
typedef int8_t jbyte;
typedef uint16_t jchar;
typedef int16_t jshort;
typedef int32_t jint;
typedef int64_t jlong;
typedef float jfloat;
typedef double jdouble;
typedef jint jsize;

class _jobject {};
class _jclass : public _jobject {};
class _jstring : public _jobject {};
class _jarray : public _jobject {};
class _jobjectArray : public _jarray {};
class _jbooleanArray : public _jarray {};
class _jbyteArray : public _jarray {};
class _jcharArray : public _jarray {};
class _jshortArray : public _jarray {};
class _jintArray : public _jarray {};
class _jlongArray : public _jarray {};
class _jfloatArray : public _jarray {};
class _jdoubleArray : public _jarray {};
class _jthrowable : public _jobject {};

typedef _jobject* jobject;
typedef _jclass* jclass;
typedef _jstring* jstring;
typedef _jarray* jarray;
typedef _jobjectArray* jobjectArray;
typedef _jbooleanArray* jbooleanArray;
typedef _jbyteArray* jbyteArray;
typedef _jcharArray* jcharArray;
typedef _jshortArray* jshortArray;
typedef _jintArray* jintArray;
typedef _jlongArray* jlongArray;
typedef _jfloatArray* jfloatArray;
typedef _jdoubleArray* jdoubleArray;
typedef _jthrowable* jthrowable;
typedef _jobject* jweak;

struct _jfieldID;
typedef struct _jfieldID* jfieldID;
struct _jmethodID;
typedef struct _jmethodID* jmethodID;

union jvalue {
    jboolean z;
    jbyte b;
    jchar c;
    jshort s;
    jint i;
    jlong j;
    jfloat f;
    jdouble d;
    jobject l;
};

enum jobjectRefType {
    JNIInvalidRefType = 0,
    JNILocalRefType = 1,
    JNIGlobalRefType = 2,
    JNIWeakGlobalRefType = 3
};

struct JNINativeMethod {
    const char* name;
    const char* signature;
    void* fnPtr;
};

struct _JNIEnv;
struct _JavaVM;
typedef _JNIEnv JNIEnv;
typedef _JavaVM JavaVM;

#define JNI_FALSE 0
#define JNI_TRUE 1
#define JNI_OK 0
#define JNI_ERR (-1)
#define JNI_COMMIT 1
#define JNI_ABORT 2
#define JNIEXPORT __attribute__((visibility("default")))
#define JNICALL

struct JNINativeInterface {
    void* reserved0;
    void* reserved1;
    void* reserved2;
    void* reserved3;
    jint (*GetVersion)(JNIEnv*);
    jclass (*DefineClass)(JNIEnv*, const char* name, jobject loader, const jbyte* buf, jsize len);
    jclass (*FindClass)(JNIEnv*, const char* name);
    jmethodID (*FromReflectedMethod)(JNIEnv*, jobject method);
    jfieldID (*FromReflectedField)(JNIEnv*, jobject field);
    jobject (*ToReflectedMethod)(JNIEnv*, jclass cls, jmethodID methodID, jboolean isStatic);
    jclass (*GetSuperclass)(JNIEnv*, jclass sub);
    jboolean (*IsAssignableFrom)(JNIEnv*, jclass sub, jclass sup);
    jobject (*ToReflectedField)(JNIEnv*, jclass cls, jfieldID fieldID, jboolean isStatic);
    jint (*Throw)(JNIEnv*, jthrowable obj);
    jint (*ThrowNew)(JNIEnv*, jclass clazz, const char* msg);
    jthrowable (*ExceptionOccurred)(JNIEnv*);
    void (*ExceptionDescribe)(JNIEnv*);
    void (*ExceptionClear)(JNIEnv*);
    void (*FatalError)(JNIEnv*, const char* msg);
    jint (*PushLocalFrame)(JNIEnv*, jint capacity);
    jobject (*PopLocalFrame)(JNIEnv*, jobject result);
    jobject (*NewGlobalRef)(JNIEnv*, jobject lobj);
    void (*DeleteGlobalRef)(JNIEnv*, jobject gref);
    void (*DeleteLocalRef)(JNIEnv*, jobject obj);
    jboolean (*IsSameObject)(JNIEnv*, jobject obj1, jobject obj2);
    jobject (*NewLocalRef)(JNIEnv*, jobject ref);
    jint (*EnsureLocalCapacity)(JNIEnv*, jint capacity);
    jobject (*AllocObject)(JNIEnv*, jclass clazz);
    jobject (*NewObject)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jobject (*NewObjectV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jobject (*NewObjectA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jclass (*GetObjectClass)(JNIEnv*, jobject obj);
    jboolean (*IsInstanceOf)(JNIEnv*, jobject obj, jclass clazz);
    jmethodID (*GetMethodID)(JNIEnv*, jclass clazz, const char* name, const char* sig);
    jobject (*CallObjectMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jobject (*CallObjectMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jobject (*CallObjectMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue*  args);
    jboolean (*CallBooleanMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jboolean (*CallBooleanMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jboolean (*CallBooleanMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue*  args);
    jbyte (*CallByteMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jbyte (*CallByteMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jbyte (*CallByteMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue* args);
    jchar (*CallCharMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jchar (*CallCharMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jchar (*CallCharMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue* args);
    jshort (*CallShortMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jshort (*CallShortMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jshort (*CallShortMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue* args);
    jint (*CallIntMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jint (*CallIntMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jint (*CallIntMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue* args);
    jlong (*CallLongMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jlong (*CallLongMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jlong (*CallLongMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue* args);
    jfloat (*CallFloatMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jfloat (*CallFloatMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jfloat (*CallFloatMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue* args);
    jdouble (*CallDoubleMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    jdouble (*CallDoubleMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    jdouble (*CallDoubleMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue* args);
    void (*CallVoidMethod)(JNIEnv*, jobject obj, jmethodID methodID, ...);
    void (*CallVoidMethodV)(JNIEnv*, jobject obj, jmethodID methodID, va_list args);
    void (*CallVoidMethodA)(JNIEnv*, jobject obj, jmethodID methodID, const jvalue*  args);
    jobject (*CallNonvirtualObjectMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jobject (*CallNonvirtualObjectMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jobject (*CallNonvirtualObjectMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue*  args);
    jboolean (*CallNonvirtualBooleanMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jboolean (*CallNonvirtualBooleanMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jboolean (*CallNonvirtualBooleanMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue*  args);
    jbyte (*CallNonvirtualByteMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jbyte (*CallNonvirtualByteMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jbyte (*CallNonvirtualByteMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue* args);
    jchar (*CallNonvirtualCharMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jchar (*CallNonvirtualCharMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jchar (*CallNonvirtualCharMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue* args);
    jshort (*CallNonvirtualShortMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jshort (*CallNonvirtualShortMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jshort (*CallNonvirtualShortMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue* args);
    jint (*CallNonvirtualIntMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jint (*CallNonvirtualIntMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jint (*CallNonvirtualIntMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue* args);
    jlong (*CallNonvirtualLongMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jlong (*CallNonvirtualLongMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jlong (*CallNonvirtualLongMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue* args);
    jfloat (*CallNonvirtualFloatMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jfloat (*CallNonvirtualFloatMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jfloat (*CallNonvirtualFloatMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue* args);
    jdouble (*CallNonvirtualDoubleMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    jdouble (*CallNonvirtualDoubleMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    jdouble (*CallNonvirtualDoubleMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue* args);
    void (*CallNonvirtualVoidMethod)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, ...);
    void (*CallNonvirtualVoidMethodV)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, va_list args);
    void (*CallNonvirtualVoidMethodA)(JNIEnv*, jobject obj, jclass clazz, jmethodID methodID, const jvalue*  args);
    jfieldID (*GetFieldID)(JNIEnv*, jclass clazz, const char* name, const char* sig);
    jobject (*GetObjectField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jboolean (*GetBooleanField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jbyte (*GetByteField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jchar (*GetCharField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jshort (*GetShortField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jint (*GetIntField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jlong (*GetLongField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jfloat (*GetFloatField)(JNIEnv*, jobject obj, jfieldID fieldID);
    jdouble (*GetDoubleField)(JNIEnv*, jobject obj, jfieldID fieldID);
    void (*SetObjectField)(JNIEnv*, jobject obj, jfieldID fieldID, jobject val);
    void (*SetBooleanField)(JNIEnv*, jobject obj, jfieldID fieldID, jboolean val);
    void (*SetByteField)(JNIEnv*, jobject obj, jfieldID fieldID, jbyte val);
    void (*SetCharField)(JNIEnv*, jobject obj, jfieldID fieldID, jchar val);
    void (*SetShortField)(JNIEnv*, jobject obj, jfieldID fieldID, jshort val);
    void (*SetIntField)(JNIEnv*, jobject obj, jfieldID fieldID, jint val);
    void (*SetLongField)(JNIEnv*, jobject obj, jfieldID fieldID, jlong val);
    void (*SetFloatField)(JNIEnv*, jobject obj, jfieldID fieldID, jfloat val);
    void (*SetDoubleField)(JNIEnv*, jobject obj, jfieldID fieldID, jdouble val);
    jmethodID (*GetStaticMethodID)(JNIEnv*, jclass clazz, const char* name, const char* sig);
    jobject (*CallStaticObjectMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jobject (*CallStaticObjectMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jobject (*CallStaticObjectMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jboolean (*CallStaticBooleanMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jboolean (*CallStaticBooleanMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jboolean (*CallStaticBooleanMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jbyte (*CallStaticByteMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jbyte (*CallStaticByteMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jbyte (*CallStaticByteMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jchar (*CallStaticCharMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jchar (*CallStaticCharMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jchar (*CallStaticCharMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jshort (*CallStaticShortMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jshort (*CallStaticShortMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jshort (*CallStaticShortMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jint (*CallStaticIntMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jint (*CallStaticIntMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jint (*CallStaticIntMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jlong (*CallStaticLongMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jlong (*CallStaticLongMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jlong (*CallStaticLongMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jfloat (*CallStaticFloatMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jfloat (*CallStaticFloatMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jfloat (*CallStaticFloatMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    jdouble (*CallStaticDoubleMethod)(JNIEnv*, jclass clazz, jmethodID methodID, ...);
    jdouble (*CallStaticDoubleMethodV)(JNIEnv*, jclass clazz, jmethodID methodID, va_list args);
    jdouble (*CallStaticDoubleMethodA)(JNIEnv*, jclass clazz, jmethodID methodID, const jvalue* args);
    void (*CallStaticVoidMethod)(JNIEnv*, jclass cls, jmethodID methodID, ...);
    void (*CallStaticVoidMethodV)(JNIEnv*, jclass cls, jmethodID methodID, va_list args);
    void (*CallStaticVoidMethodA)(JNIEnv*, jclass cls, jmethodID methodID, const jvalue*  args);
    jfieldID (*GetStaticFieldID)(JNIEnv*, jclass clazz, const char* name, const char* sig);
    jobject (*GetStaticObjectField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jboolean (*GetStaticBooleanField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jbyte (*GetStaticByteField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jchar (*GetStaticCharField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jshort (*GetStaticShortField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jint (*GetStaticIntField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jlong (*GetStaticLongField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jfloat (*GetStaticFloatField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    jdouble (*GetStaticDoubleField)(JNIEnv*, jclass clazz, jfieldID fieldID);
    void (*SetStaticObjectField)(JNIEnv*, jclass clazz, jfieldID fieldID, jobject value);
    void (*SetStaticBooleanField)(JNIEnv*, jclass clazz, jfieldID fieldID, jboolean value);
    void (*SetStaticByteField)(JNIEnv*, jclass clazz, jfieldID fieldID, jbyte value);
    void (*SetStaticCharField)(JNIEnv*, jclass clazz, jfieldID fieldID, jchar value);
    void (*SetStaticShortField)(JNIEnv*, jclass clazz, jfieldID fieldID, jshort value);
    void (*SetStaticIntField)(JNIEnv*, jclass clazz, jfieldID fieldID, jint value);
    void (*SetStaticLongField)(JNIEnv*, jclass clazz, jfieldID fieldID, jlong value);
    void (*SetStaticFloatField)(JNIEnv*, jclass clazz, jfieldID fieldID, jfloat value);
    void (*SetStaticDoubleField)(JNIEnv*, jclass clazz, jfieldID fieldID, jdouble value);
    jstring (*NewString)(JNIEnv*, const jchar* unicode, jsize len);
    jsize (*GetStringLength)(JNIEnv*, jstring str);
    const jchar* (*GetStringChars)(JNIEnv*, jstring str, jboolean* isCopy);
    void (*ReleaseStringChars)(JNIEnv*, jstring str, const jchar* chars);
    jstring (*NewStringUTF)(JNIEnv*, const char* utf);
    jsize (*GetStringUTFLength)(JNIEnv*, jstring str);
    const char* (*GetStringUTFChars)(JNIEnv*, jstring str, jboolean* isCopy);
    void (*ReleaseStringUTFChars)(JNIEnv*, jstring str, const char* chars);
    jsize (*GetArrayLength)(JNIEnv*, jarray array);
    jobjectArray (*NewObjectArray)(JNIEnv*, jsize len, jclass clazz, jobject init);
    jobject (*GetObjectArrayElement)(JNIEnv*, jobjectArray array, jsize index);
    void (*SetObjectArrayElement)(JNIEnv*, jobjectArray array, jsize index, jobject val);
    jbooleanArray (*NewBooleanArray)(JNIEnv*, jsize len);
    jbyteArray (*NewByteArray)(JNIEnv*, jsize len);
    jcharArray (*NewCharArray)(JNIEnv*, jsize len);
    jshortArray (*NewShortArray)(JNIEnv*, jsize len);
    jintArray (*NewIntArray)(JNIEnv*, jsize len);
    jlongArray (*NewLongArray)(JNIEnv*, jsize len);
    jfloatArray (*NewFloatArray)(JNIEnv*, jsize len);
    jdoubleArray (*NewDoubleArray)(JNIEnv*, jsize len);
    jboolean* (*GetBooleanArrayElements)(JNIEnv*, jbooleanArray array, jboolean* isCopy);
    jbyte* (*GetByteArrayElements)(JNIEnv*, jbyteArray array, jboolean* isCopy);
    jchar* (*GetCharArrayElements)(JNIEnv*, jcharArray array, jboolean* isCopy);
    jshort* (*GetShortArrayElements)(JNIEnv*, jshortArray array, jboolean* isCopy);
    jint* (*GetIntArrayElements)(JNIEnv*, jintArray array, jboolean* isCopy);
    jlong* (*GetLongArrayElements)(JNIEnv*, jlongArray array, jboolean* isCopy);
    jfloat* (*GetFloatArrayElements)(JNIEnv*, jfloatArray array, jboolean* isCopy);
    jdouble* (*GetDoubleArrayElements)(JNIEnv*, jdoubleArray array, jboolean* isCopy);
    void (*ReleaseBooleanArrayElements)(JNIEnv*, jbooleanArray array, jboolean* elems, jint mode);
    void (*ReleaseByteArrayElements)(JNIEnv*, jbyteArray array, jbyte* elems, jint mode);
    void (*ReleaseCharArrayElements)(JNIEnv*, jcharArray array, jchar* elems, jint mode);
    void (*ReleaseShortArrayElements)(JNIEnv*, jshortArray array, jshort* elems, jint mode);
    void (*ReleaseIntArrayElements)(JNIEnv*, jintArray array, jint* elems, jint mode);
    void (*ReleaseLongArrayElements)(JNIEnv*, jlongArray array, jlong* elems, jint mode);
    void (*ReleaseFloatArrayElements)(JNIEnv*, jfloatArray array, jfloat* elems, jint mode);
    void (*ReleaseDoubleArrayElements)(JNIEnv*, jdoubleArray array, jdouble* elems, jint mode);
    void (*GetBooleanArrayRegion)(JNIEnv*, jbooleanArray array, jsize start, jsize l, jboolean* buf);
    void (*GetByteArrayRegion)(JNIEnv*, jbyteArray array, jsize start, jsize len, jbyte* buf);
    void (*GetCharArrayRegion)(JNIEnv*, jcharArray array, jsize start, jsize len, jchar* buf);
    void (*GetShortArrayRegion)(JNIEnv*, jshortArray array, jsize start, jsize len, jshort* buf);
    void (*GetIntArrayRegion)(JNIEnv*, jintArray array, jsize start, jsize len, jint* buf);
    void (*GetLongArrayRegion)(JNIEnv*, jlongArray array, jsize start, jsize len, jlong* buf);
    void (*GetFloatArrayRegion)(JNIEnv*, jfloatArray array, jsize start, jsize len, jfloat* buf);
    void (*GetDoubleArrayRegion)(JNIEnv*, jdoubleArray array, jsize start, jsize len, jdouble* buf);
    void (*SetBooleanArrayRegion)(JNIEnv*, jbooleanArray array, jsize start, jsize l, const jboolean* buf);
    void (*SetByteArrayRegion)(JNIEnv*, jbyteArray array, jsize start, jsize len, const jbyte* buf);
    void (*SetCharArrayRegion)(JNIEnv*, jcharArray array, jsize start, jsize len, const jchar* buf);
    void (*SetShortArrayRegion)(JNIEnv*, jshortArray array, jsize start, jsize len, const jshort* buf);
    void (*SetIntArrayRegion)(JNIEnv*, jintArray array, jsize start, jsize len, const jint* buf);
    void (*SetLongArrayRegion)(JNIEnv*, jlongArray array, jsize start, jsize len, const jlong* buf);
    void (*SetFloatArrayRegion)(JNIEnv*, jfloatArray array, jsize start, jsize len, const jfloat* buf);
    void (*SetDoubleArrayRegion)(JNIEnv*, jdoubleArray array, jsize start, jsize len, const jdouble* buf);
    jint (*RegisterNatives)(JNIEnv*, jclass clazz, const JNINativeMethod* methods, jint nMethods);
    jint (*UnregisterNatives)(JNIEnv*, jclass clazz);
    jint (*MonitorEnter)(JNIEnv*, jobject obj);
    jint (*MonitorExit)(JNIEnv*, jobject obj);
    jint (*GetJavaVM)(JNIEnv*, JavaVM* *vm);
    void (*GetStringRegion)(JNIEnv*, jstring str, jsize start, jsize len, jchar* buf);
    void (*GetStringUTFRegion)(JNIEnv*, jstring str, jsize start, jsize len, char* buf);
    void* (*GetPrimitiveArrayCritical)(JNIEnv*, jarray array, jboolean* isCopy);
    void (*ReleasePrimitiveArrayCritical)(JNIEnv*, jarray array, void* carray, jint mode);
    const jchar* (*GetStringCritical)(JNIEnv*, jstring string, jboolean* isCopy);
    void (*ReleaseStringCritical)(JNIEnv*, jstring string, const jchar* cstring);
    jweak (*NewWeakGlobalRef)(JNIEnv*, jobject obj);
    void (*DeleteWeakGlobalRef)(JNIEnv*, jweak ref);
    jboolean (*ExceptionCheck)(JNIEnv*);
    jobject (*NewDirectByteBuffer)(JNIEnv* env, void* address, jlong capacity);
    void* (*GetDirectBufferAddress)(JNIEnv* env, jobject buf);
    jlong (*GetDirectBufferCapacity)(JNIEnv* env, jobject buf);
    jobjectRefType (*GetObjectRefType)(JNIEnv* env, jobject obj);
};

// only the wrappers the library has out of line are here; add others as the code needs them.
struct _JNIEnv {
    const JNINativeInterface* functions;

    jclass FindClass(const char* name) { return functions->FindClass(this, name); }
    jint PushLocalFrame(jint capacity) { return functions->PushLocalFrame(this, capacity); }
    jobject PopLocalFrame(jobject result) { return functions->PopLocalFrame(this, result); }
    jobject NewGlobalRef(jobject obj) { return functions->NewGlobalRef(this, obj); }
    void DeleteGlobalRef(jobject globalRef) { functions->DeleteGlobalRef(this, globalRef); }
    void DeleteLocalRef(jobject localRef) { functions->DeleteLocalRef(this, localRef); }
    jclass GetObjectClass(jobject obj) { return functions->GetObjectClass(this, obj); }
    jmethodID GetMethodID(jclass clazz, const char* name, const char* sig) { return functions->GetMethodID(this, clazz, name, sig); }
    jmethodID GetStaticMethodID(jclass clazz, const char* name, const char* sig) { return functions->GetStaticMethodID(this, clazz, name, sig); }

    jobject NewObject(jclass clazz, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        jobject result = functions->NewObjectV(this, clazz, methodID, args);
        va_end(args);
        return result;
    }

    jobject CallObjectMethod(jobject obj, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        jobject result = functions->CallObjectMethodV(this, obj, methodID, args);
        va_end(args);
        return result;
    }

    jboolean CallBooleanMethod(jobject obj, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        jboolean result = functions->CallBooleanMethodV(this, obj, methodID, args);
        va_end(args);
        return result;
    }

    jint CallIntMethod(jobject obj, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        jint result = functions->CallIntMethodV(this, obj, methodID, args);
        va_end(args);
        return result;
    }

    void CallVoidMethod(jobject obj, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        functions->CallVoidMethodV(this, obj, methodID, args);
        va_end(args);
    }

    jobject CallStaticObjectMethod(jclass clazz, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        jobject result = functions->CallStaticObjectMethodV(this, clazz, methodID, args);
        va_end(args);
        return result;
    }

    jboolean CallStaticBooleanMethod(jclass clazz, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        jboolean result = functions->CallStaticBooleanMethodV(this, clazz, methodID, args);
        va_end(args);
        return result;
    }

    jint CallStaticIntMethod(jclass clazz, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        jint result = functions->CallStaticIntMethodV(this, clazz, methodID, args);
        va_end(args);
        return result;
    }

    void CallStaticVoidMethod(jclass clazz, jmethodID methodID, ...)
    {
        va_list args;
        va_start(args, methodID);
        functions->CallStaticVoidMethodV(this, clazz, methodID, args);
        va_end(args);
    }

    jstring NewStringUTF(const char* bytes) { return functions->NewStringUTF(this, bytes); }
    const char* GetStringUTFChars(jstring string, jboolean* isCopy) { return functions->GetStringUTFChars(this, string, isCopy); }
    void ReleaseStringUTFChars(jstring string, const char* utf) { functions->ReleaseStringUTFChars(this, string, utf); }
    jsize GetArrayLength(jarray array) { return functions->GetArrayLength(this, array); }
    jobjectArray NewObjectArray(jsize length, jclass elementClass, jobject initialElement) { return functions->NewObjectArray(this, length, elementClass, initialElement); }
    jobject GetObjectArrayElement(jobjectArray array, jsize index) { return functions->GetObjectArrayElement(this, array, index); }
    void SetObjectArrayElement(jobjectArray array, jsize index, jobject value) { functions->SetObjectArrayElement(this, array, index, value); }
    jint* GetIntArrayElements(jintArray array, jboolean* isCopy) { return functions->GetIntArrayElements(this, array, isCopy); }
    jfloat* GetFloatArrayElements(jfloatArray array, jboolean* isCopy) { return functions->GetFloatArrayElements(this, array, isCopy); }
    void ReleaseIntArrayElements(jintArray array, jint* elems, jint mode) { functions->ReleaseIntArrayElements(this, array, elems, mode); }
    void ReleaseFloatArrayElements(jfloatArray array, jfloat* elems, jint mode) { functions->ReleaseFloatArrayElements(this, array, elems, mode); }
};

struct JNIInvokeInterface {
    void* reserved0;
    void* reserved1;
    void* reserved2;
    jint (*DestroyJavaVM)(JavaVM*);
    jint (*AttachCurrentThread)(JavaVM*, JNIEnv**, void*);
    jint (*DetachCurrentThread)(JavaVM*);
    jint (*GetEnv)(JavaVM*, void**, jint);
    jint (*AttachCurrentThreadAsDaemon)(JavaVM*, JNIEnv**, void*);
};

struct _JavaVM {
    const JNIInvokeInterface* functions;

    jint AttachCurrentThread(JNIEnv** p_env, void* thr_args) { return functions->AttachCurrentThread(this, p_env, thr_args); }
    jint DetachCurrentThread() { return functions->DetachCurrentThread(this); }
    jint GetEnv(void** env, jint version) { return functions->GetEnv(this, env, version); }
};
