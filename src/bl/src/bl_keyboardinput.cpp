#include "bl_keyboardinput.h"

#include "jni.h"

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

struct SKeyboardManager {
    BlKeyboardTextFunc onDismiss; // 0x0
    BlKeyboardTextFunc onChanged; // 0x4
    void* context; // 0x8
    int visible; // 0xc
    char text[0x800]; // 0x10
};
CHECK_OFFSET(SKeyboardManager, text, 0x10);
CHECK_SIZE(SKeyboardManager, 0x810);

// 0011c1bc
void* BlKeyboardManager_Create(BlKeyboardTextFunc onDismiss, BlKeyboardTextFunc onChanged, void* context)
{
    SKeyboardManager* manager = static_cast<SKeyboardManager*>(malloc(sizeof(SKeyboardManager)));
    if (manager == nullptr)
        return nullptr;
    manager->onDismiss = onDismiss;
    manager->onChanged = onChanged;
    manager->context = context;
    manager->visible = 0;
    // port: the original leaves the text unset (fresh android memory is zero); it is drawn every frame.
    manager->text[0] = '\0';
    return manager;
}

// 0011c200
blErrorCode BlKeyboardManager_Free(void* manager)
{
    if (manager != nullptr)
        free(manager);
    return kBlErrorSuccess;
}

// 0011c220: the manager goes to java as a long and comes back in the natives below. the hint string leaks.
blErrorCode BlKeyboardManager_RequestInput(void* handle, const char* text, int inputType, int maxLength,
                                           const char* hint)
{
    if (text == nullptr)
        text = "";
    SKeyboardManager* manager = static_cast<SKeyboardManager*>(handle);
    BlStrCpy(manager->text, text, sizeof(manager->text));
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jstring jtext = env->NewStringUTF(text);
    jstring jhint = env->NewStringUTF(hint);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "requestKeyboardInput", "(Ljava/lang/String;IIJLjava/lang/String;)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, jtext, inputType, maxLength,
                        static_cast<jlong>(reinterpret_cast<intptr_t>(manager)), jhint);
    env->DeleteLocalRef(jtext);
    manager->visible = 1;
    return kBlErrorSuccess;
}

// 0011c318
const char* BlKeyboardManager_Contents(void* manager)
{
    return static_cast<SKeyboardManager*>(manager)->text;
}

// 0011c32c
void BlKeyboardManager_Dismiss(void* handle)
{
    SKeyboardManager* manager = static_cast<SKeyboardManager*>(handle);
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass cls = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(cls, "dismissKeyboard", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    manager->visible = 0;
}

// 0011c3b0
int BlKeyboardManager_IsKeyboardVisible(void* manager)
{
    return static_cast<SKeyboardManager*>(manager)->visible;
}

// 0011c3c4: the text is not copied into the manager here.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_KeyboardInputMgrDismiss(JNIEnv* env, jobject obj,
                                                                                            jstring text, jlong handle)
{
    SKeyboardManager* manager = reinterpret_cast<SKeyboardManager*>(static_cast<intptr_t>(handle));
    jboolean isCopy;
    const char* chars = env->GetStringUTFChars(text, &isCopy);
    if (manager->onDismiss != nullptr)
        manager->onDismiss(chars, manager->context);
    env->ReleaseStringUTFChars(text, chars);
    manager->visible = 0;
}

// 0011c41c
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_KeyboardInputMgrChanged(JNIEnv* env, jobject obj,
                                                                                            jstring text, jlong handle)
{
    SKeyboardManager* manager = reinterpret_cast<SKeyboardManager*>(static_cast<intptr_t>(handle));
    jboolean isCopy;
    const char* chars = env->GetStringUTFChars(text, &isCopy);
    BlStrCpy(manager->text, chars, sizeof(manager->text));
    if (manager->onChanged != nullptr)
        manager->onChanged(chars, manager->context);
    env->ReleaseStringUTFChars(text, chars);
}
