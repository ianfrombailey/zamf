#include "bl_facebook.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "bl_http.h"
#include "jni.h"
#include "libjson.h"

#include <cstdio>
#include <cstdlib>
#include <pthread.h>
#include <unistd.h>

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// bl_platform (no object of its own known).
void* BlPlatform_CreateAutoReleasePool();
void BlPlatform_DeleteAutoReleasePool(void* pool);

struct SFacebook;
typedef void (*FacebookResponseFunc)(SFacebook* facebook, blHttpResponseInfo* info);

struct SFacebook {
    void* request; // 0x0
    char authToken[0x204]; // 0x4
    char appId[0x80]; // 0x208
    pthread_t* thread; // 0x288
    int running; // 0x28c
    int busy; // 0x290: a request is queued for the worker
    u8 buffer[0x4000]; // 0x294
    FacebookResponseFunc onResponse; // 0x4294
    int hasId; // 0x4298
    char id[0x80]; // 0x429c: "fb_" and the user id
    char displayName[0x100]; // 0x431c
    int tokenInvalid; // 0x441c
    void* friendContext; // 0x4420
    BlFacebookFriendFunc friendCallback; // 0x4424
    void* checkContext; // 0x4428
    BlFacebookCheckTokenFunc checkCallback; // 0x442c
    void* autoReleasePool; // 0x4430
    void* postContext; // 0x4434
    BlFacebookPostFunc postCallback; // 0x4438
    void* object; // 0x443c
    char likeId[0x80]; // 0x4440
};
CHECK_OFFSET(SFacebook, buffer, 0x294);
CHECK_OFFSET(SFacebook, onResponse, 0x4294);
CHECK_OFFSET(SFacebook, tokenInvalid, 0x441c);
CHECK_OFFSET(SFacebook, object, 0x443c);
CHECK_SIZE(SFacebook, 0x44c0);

// 003fe738: the body sent with graph requests.
static const char* s_requestBody = " ";
// 003ffa20
static BlFacebookLoginFunc s_loginCallback;
// 003ffa24
static void* s_loginContext;

// 001082f4
void OS_DestroyFBObject(void* object)
{
}

// 001082fc
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_facebookCallback(JNIEnv* env, jobject obj,
                                                                                     jstring token)
{
    jboolean isCopy;
    if (s_loginCallback == nullptr)
        return;
    if (token == nullptr) {
        s_loginCallback(kBlFbLoginCancelled, nullptr, 0, s_loginContext);
    } else {
        const char* text = env->GetStringUTFChars(token, &isCopy);
        s_loginCallback(kBlFbLoginSuccess, text, 0, s_loginContext);
        env->ReleaseStringUTFChars(token, text);
    }
}

// 00108380: the callback and context come back as the longs given to facebookRequest.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_facebookRequestCallback(JNIEnv* env,
                                                                                            jobject obj,
                                                                                            jstring reply,
                                                                                            jlong callback,
                                                                                            jlong context)
{
    jboolean isCopy;
    BlFacebookRequestFunc function = reinterpret_cast<BlFacebookRequestFunc>(static_cast<intptr_t>(callback));
    void* data = reinterpret_cast<void*>(static_cast<intptr_t>(context));
    const char* text = env->GetStringUTFChars(reply, &isCopy);
    function(1, text, data);
    env->ReleaseStringUTFChars(reply, text);
}

// 001083c8: appId, token and c are not passed on.
int OS_ShowAppRequestDialog(void* object, const char* appId, const char* token, const char* a, const char* b,
                            const char* c, const char* d, const char* e, BlFacebookRequestFunc callback,
                            void* context)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jstring aString = env->NewStringUTF(a);
    jstring bString = env->NewStringUTF(b);
    jstring dString = env->NewStringUTF(d);
    jstring eString = env->NewStringUTF(e);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "facebookRequest",
                                        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;JJ)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, aString, bString, dString, eString,
                        static_cast<jlong>(reinterpret_cast<intptr_t>(callback)),
                        static_cast<jlong>(reinterpret_cast<intptr_t>(context)));
    env->DeleteLocalRef(aString);
    env->DeleteLocalRef(bString);
    env->DeleteLocalRef(dString);
    env->DeleteLocalRef(eString);
    return 0;
}

// 001084e4
void OS_LaunchedWithRawUrl(void* object, const char* url)
{
}

// 001084f0
void OS_SetAuthToken(void* object, const char* token)
{
}

// 001084fc: the original returns whatever is left in r0; there is no object on android.
void* OS_CreateFBObject(const char* appId, const char* extra)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jstring idString = env->NewStringUTF(appId);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "facebookCreate", "(Ljava/lang/String;)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, idString, extra);
    env->DeleteLocalRef(idString);
    return nullptr;
}

// 00108590
int OS_DoLogin(void* object, const char* appId, BlFacebookLoginFunc callback, void* context)
{
    s_loginCallback = callback;
    s_loginContext = context;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "facebookLogin", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    return 0;
}

// 0010862c
void OS_Logout(void* object)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "facebookLogout", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
}

// 001086a4
blErrorCode BlFacebook_SetAuthToken(void* handle, const char* token)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    BlStrCpy(fb->authToken, token, sizeof(fb->authToken));
    OS_SetAuthToken(fb->object, token);
    return kBlErrorSuccess;
}

// 00108710
static void L_AddAccessToken(SFacebook* fb, const char* path, char* url)
{
    sprintf(url, "%s?access_token=%s", path, fb->authToken);
}

// 0010873c: the /me reply. an error message reaches the callback twice, the second time without text.
static void L_OnMe(SFacebook* fb, blHttpResponseInfo* info)
{
    if (info->status != 200) {
        if (fb->checkCallback != nullptr)
            fb->checkCallback(kFacebookCheckTokenError, "", fb->checkContext);
        return;
    }
    JSONNODE* root = json_parse(reinterpret_cast<const char*>(info->body));
    JSONNODE* error = json_get(root, "error");
    if (error == nullptr) {
        JSONNODE* id = json_get(root, "id");
        if (id != nullptr) {
            BlStrCpy(fb->id, "fb_", sizeof(fb->id));
            BlStrCat(fb->id, json_as_string(id), sizeof(fb->id));
            fb->hasId = 1;
        }
        JSONNODE* name = json_get(root, "first_name");
        if (name != nullptr)
            BlStrCpy(fb->displayName, json_as_string(name), sizeof(fb->displayName));
        OS_SetAuthToken(fb->object, fb->authToken);
        if (fb->checkCallback != nullptr)
            fb->checkCallback(kFacebookCheckTokenOk, nullptr, fb->checkContext);
    } else {
        JSONNODE* message = json_get(error, "message");
        if (message != nullptr) {
            if (fb->tokenInvalid == 0)
                fb->tokenInvalid = 1;
            if (fb->checkCallback != nullptr)
                fb->checkCallback(kFacebookCheckTokenError, json_as_string(message), fb->checkContext);
        }
        if (fb->checkCallback != nullptr)
            fb->checkCallback(kFacebookCheckTokenError, nullptr, fb->checkContext);
    }
    json_delete(root);
}

// 00108924
const char* BlFacebook_GetMyDisplayName(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        return nullptr;
    if (BlFacebook_IsConnected(fb) == 0)
        return nullptr;
    return fb->displayName;
}

// 00108960
static void L_RequestMe(SFacebook* fb)
{
    char url[0x800];
    if (fb->busy != 0)
        return;
    fb->hasId = 0;
    BlHttpRequest_SetMethod(fb->request, kBlHttpGet);
    L_AddAccessToken(fb, "/me", url);
    BlHttpRequest_SetResource(fb->request, url);
    fb->onResponse = L_OnMe;
    fb->busy = 1;
}

// 00108a10
bool BlFacebook_CheckToken(void* handle, BlFacebookCheckTokenFunc callback, void* context)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    fb->checkContext = context;
    fb->checkCallback = callback;
    bool haveToken = fb->authToken[0] != '\0';
    if (haveToken)
        L_RequestMe(fb);
    return haveToken;
}

// 00108a54: runs the queued request and hands the reply to its handler.
static void* L_WorkerThread(void* arg)
{
    SFacebook* fb = static_cast<SFacebook*>(arg);
    blHttpResponseInfo info;
    fb->autoReleasePool = BlPlatform_CreateAutoReleasePool();
    while (fb->running != 0) {
        if (fb->busy == 0) {
            usleep(200000);
            continue;
        }
        BlMemZero(&info, sizeof(info));
        blErrorCode error = BlHttpRequest_Execute(fb->request, &info, fb->buffer, sizeof(fb->buffer));
        if (error == kBlErrorNetworkTimedOut)
            info.status = 5002;
        else if (error != kBlErrorSuccess)
            info.status = 5100;
        if (fb->onResponse != nullptr && fb->running != 0)
            fb->onResponse(fb, &info);
        fb->busy = 0;
    }
    BlPlatform_DeleteAutoReleasePool(fb->autoReleasePool);
    return nullptr;
}

// 00108b4c
void* BlFacebook_Create(const char* appId)
{
    SFacebook* fb = static_cast<SFacebook*>(malloc(sizeof(SFacebook)));
    if (fb == nullptr)
        return nullptr;
    BlMemZero(fb, sizeof(SFacebook));
    fb->request = BlHttpRequest_Create(0x1000, 1, nullptr);
    BlHttpRequest_SetTimeout(fb->request, 5000);
    BlHttpRequest_SetHost(fb->request, "graph.facebook.com");
    BlHttpRequest_SetUseHttps(fb->request, 1);
    fb->thread = static_cast<pthread_t*>(malloc(sizeof(pthread_t)));
    BlMemZero(fb->thread, sizeof(pthread_t));
    fb->running = 1;
    fb->busy = 0;
    fb->tokenInvalid = 0;
    BlStrCpy(fb->appId, appId, sizeof(fb->appId));
    fb->object = OS_CreateFBObject(appId, "");
    BlFacebook_SetAuthToken(fb, "");
    pthread_create(fb->thread, nullptr, L_WorkerThread, fb);
    return fb;
}

// 00108c7c
blErrorCode BlFacebook_SuspendThread(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    fb->running = 0;
    pthread_join(*fb->thread, nullptr);
    return kBlErrorSuccess;
}

// 00108cac
blErrorCode BlFacebook_RestartWorkerThread(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    fb->running = 1;
    fb->busy = 0;
    pthread_create(fb->thread, nullptr, L_WorkerThread, fb);
    return kBlErrorSuccess;
}

// 00108cf0
blErrorCode BlFacebook_Destroy(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    fb->running = 0;
    pthread_join(*fb->thread, nullptr);
    if (fb->thread != nullptr)
        free(fb->thread);
    BlHttpRequest_Destroy(fb->request);
    fb->request = nullptr;
    if (fb->object != nullptr) {
        OS_DestroyFBObject(fb->object);
        fb->object = nullptr;
    }
    if (fb != nullptr)
        free(fb);
    return kBlErrorSuccess;
}

// 00108da0
int BlFacebook_IsConnected(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    return fb->hasId;
}

// 00108de0: the friend list reply. the callback is not null checked on the empty paths, as in the original.
static void L_OnFriends(SFacebook* fb, blHttpResponseInfo* info)
{
    if (info->status != 200 || info->body == nullptr) {
        fb->friendCallback("", "", 0, 0, fb->friendContext);
        return;
    }
    JSONNODE* root = json_parse(reinterpret_cast<const char*>(info->body));
    JSONNODE* error = json_get(root, "error");
    if (error != nullptr) {
        json_get(error, "message");
        fb->friendCallback("", "", 0, 0, fb->friendContext);
    } else {
        JSONNODE* data = json_get(root, "data");
        if (data == nullptr) {
            fb->friendCallback("", "", 0, 0, fb->friendContext);
        } else {
            u32 count = 0;
            for (u32 i = 0; i < 1000 && json_at(data, i) != nullptr; i++)
                count++;
            if (count == 0) {
                fb->friendCallback("", "", 0, 0, fb->friendContext);
            } else {
                JSONNODE* item;
                for (u32 i = 0; i < count && (item = json_at(data, i)) != nullptr; i++) {
                    JSONNODE* uid = json_get(item, "uid");
                    JSONNODE* name = json_get(item, "first_name");
                    if (fb->friendCallback != nullptr)
                        fb->friendCallback(json_as_string(uid), json_as_string(name), i, count, fb->friendContext);
                }
            }
        }
    }
    fb->busy = 0;
    json_delete(root);
}

// 00109018
static void L_RequestFriends(SFacebook* fb)
{
    char query[256] =
        "select uid,first_name,last_name from user where is_app_user and uid in (select uid2 from friend where uid1 = me())";
    char url[0x800];
    BlEscapeForUrl(query, sizeof(query));
    BlStrPrintf(__FILE__, __LINE__, url, sizeof(url), "/fql?access_token=%s&app_id=%s&q=%s", fb->authToken,
                fb->appId, query);
    BlHttpRequest_SetMethod(fb->request, kBlHttpGet);
    BlHttpRequest_SetResource(fb->request, url);
    fb->onResponse = L_OnFriends;
    fb->busy = 1;
}

// 001090fc
blErrorCode BlFacebook_GetFriends(void* handle, BlFacebookFriendFunc callback, void* context)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (fb->busy != 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, true);
    fb->friendCallback = callback;
    fb->friendContext = context;
    L_RequestFriends(fb);
    return kBlErrorSuccess;
}

// 00109184
void BlFacebook_ClearStoredSession(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return;
    }
    BlFacebook_SetAuthToken(fb, "");
    fb->tokenInvalid = 0;
    fb->hasId = 0;
    OS_Logout(fb->object);
}

// 001091f0: the id without its "fb_" prefix.
const char* BlFacebook_GetMyRawId(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return nullptr;
    }
    if (fb->hasId == 0)
        return nullptr;
    if (strlen(fb->id) < 3)
        return nullptr;
    return fb->id + 3;
}

// 0010925c
const char* BlFacebook_GetMyIdWithPrefix(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return nullptr;
    }
    if (fb->hasId == 0)
        return nullptr;
    return fb->id;
}

// 001092b0
static void L_OnPost(SFacebook* fb, blHttpResponseInfo* info)
{
    if (info->status == 200) {
        if (fb->postCallback != nullptr)
            fb->postCallback(kBlFacebookPostOk, fb->postContext);
    } else if (fb->postCallback != nullptr) {
        fb->postCallback(kBlFacebookPostFailed, fb->postContext);
    }
}

// 00109308
blErrorCode BlFacebook_PostToMyFeed(void* handle, const char* message, const char* link, const char* caption,
                                    const char* name, const char* description, BlFacebookPostFunc callback,
                                    void* context)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    char url[0x4000];
    if (fb == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (fb->hasId == 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, true);
    if (fb->busy != 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, true);
    fb->postContext = context;
    fb->postCallback = callback;
    BlStrPrintf(__FILE__, __LINE__, url, sizeof(url), "/%s/feed?access_token=%s", BlFacebook_GetMyRawId(fb),
                fb->authToken);
    if (message != nullptr)
        BlAddParamToUrl(0, url, "message", message, sizeof(url));
    if (link != nullptr)
        BlAddParamToUrl(0, url, "link", link, sizeof(url));
    if (name != nullptr)
        BlAddParamToUrl(0, url, "name", name, sizeof(url));
    if (caption != nullptr)
        BlAddParamToUrl(0, url, "caption", caption, sizeof(url));
    if (description != nullptr)
        BlAddParamToUrl(0, url, "description", description, sizeof(url));
    BlAddParamToUrl(0, url, "picture", "http://blammogames.com/images/gameicon_stardom.png", sizeof(url));
    BlHttpRequest_SetMethod(fb->request, kBlHttpPost);
    BlHttpRequest_SetResource(fb->request, url);
    BlHttpRequest_SetRequestBodyData(fb->request, BlStrLen(s_requestBody),
                                     reinterpret_cast<u8*>(const_cast<char*>(s_requestBody)));
    fb->onResponse = L_OnPost;
    fb->busy = 1;
    return kBlErrorSuccess;
}

// 001095b0: ok when the liked list holds likeId.
static void L_OnLikes(SFacebook* fb, blHttpResponseInfo* info)
{
    blFacebookPostResult result = kBlFacebookPostFailed;
    JSONNODE* root;
    if (info->status == 200 && (root = json_parse(reinterpret_cast<const char*>(info->body))) != nullptr) {
        JSONNODE* data = json_get(root, "data");
        if (data != nullptr) {
            JSONNODE* item;
            for (u32 i = 0; i < 10000 && (item = json_at(data, i)) != nullptr; i++) {
                if (BlStrCmp(json_as_string(json_get(item, "id")), fb->likeId) == 0) {
                    result = kBlFacebookPostOk;
                    break;
                }
            }
        }
        json_delete(root);
    }
    if (fb->postCallback != nullptr)
        fb->postCallback(result, fb->postContext);
}

// 001096ac
blErrorCode BlFacebook_DoesUserLikeThing(void* handle, const char* id, BlFacebookPostFunc callback, void* context)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    char url[0x4000];
    if (fb == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (fb->hasId == 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, true);
    if (fb->busy != 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, true);
    fb->postContext = context;
    fb->postCallback = callback;
    BlStrCpy(fb->likeId, id, sizeof(fb->likeId));
    BlStrPrintf(__FILE__, __LINE__, url, sizeof(url), "/%s/likes?access_token=%s", BlFacebook_GetMyRawId(fb),
                fb->authToken);
    BlHttpRequest_SetMethod(fb->request, kBlHttpGet);
    BlHttpRequest_SetResource(fb->request, url);
    BlHttpRequest_SetRequestBodyData(fb->request, BlStrLen(s_requestBody),
                                     reinterpret_cast<u8*>(const_cast<char*>(s_requestBody)));
    fb->onResponse = L_OnLikes;
    fb->busy = 1;
    return kBlErrorSuccess;
}

// 00109858
int BlFacebook_ShowAppRequestDialog(void* handle, const char* a, const char* b, const char* c, const char* d,
                                    const char* e, BlFacebookRequestFunc callback, void* context)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (fb->hasId == 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, true);
    if (fb->busy != 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, true);
    return OS_ShowAppRequestDialog(fb->object, fb->appId, fb->authToken, a, b, c, d, e, callback, context);
}

// 00109924: value is not used.
int BlFacebook_DoLogin(void* handle, BlFacebookLoginFunc callback, void* context, int value)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return 3;
    }
    return OS_DoLogin(fb->object, fb->appId, callback, context);
}

// 0010997c: no return after the null check, as in the original.
void BlFacebook_Logout(void* handle)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    BlFacebook_ClearStoredSession(fb);
    OS_Logout(fb->object);
}

// 001099c4: no return after the null check, as in the original.
void BlFacebook_LaunchedWithRawUrl(void* handle, const char* url)
{
    SFacebook* fb = static_cast<SFacebook*>(handle);
    if (fb == nullptr)
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    OS_LaunchedWithRawUrl(fb->object, url);
}
