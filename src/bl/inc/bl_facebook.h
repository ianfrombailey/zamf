// facebook session and graph requests on a worker thread, from bl_facebook.cpp.
#pragma once

#include "bl.h"

// only the values the code uses are known.
enum EFacebookCheckTokenResult {
    kFacebookCheckTokenOk = 0,
    kFacebookCheckTokenError = 1,
};

enum EBlFbLoginResult {
    kBlFbLoginSuccess = 1,
    kBlFbLoginCancelled = 4,
};

enum blFacebookPostResult {
    kBlFacebookPostOk = 0,
    kBlFacebookPostFailed = 1,
};

typedef void (*BlFacebookCheckTokenFunc)(EFacebookCheckTokenResult result, const char* message, void* context);
typedef void (*BlFacebookLoginFunc)(EBlFbLoginResult result, const char* token, u32 value, void* context);
typedef void (*BlFacebookPostFunc)(blFacebookPostResult result, void* context);
// (uid, first name, index, count, context); uid and name are empty strings when there are none
typedef void (*BlFacebookFriendFunc)(const char* uid, const char* name, u32 index, u32 count, void* context);
typedef void (*BlFacebookRequestFunc)(int result, const char* reply, void* context);

void OS_DestroyFBObject(void* object);
int OS_ShowAppRequestDialog(void* object, const char* appId, const char* token, const char* a, const char* b,
                            const char* c, const char* d, const char* e, BlFacebookRequestFunc callback,
                            void* context);
void OS_LaunchedWithRawUrl(void* object, const char* url);
void OS_SetAuthToken(void* object, const char* token);
void* OS_CreateFBObject(const char* appId, const char* extra);
int OS_DoLogin(void* object, const char* appId, BlFacebookLoginFunc callback, void* context);
void OS_Logout(void* object);

blErrorCode BlFacebook_SetAuthToken(void* facebook, const char* token);
const char* BlFacebook_GetMyDisplayName(void* facebook);
bool BlFacebook_CheckToken(void* facebook, BlFacebookCheckTokenFunc callback, void* context);
void* BlFacebook_Create(const char* appId);
blErrorCode BlFacebook_SuspendThread(void* facebook);
blErrorCode BlFacebook_RestartWorkerThread(void* facebook);
blErrorCode BlFacebook_Destroy(void* facebook);
int BlFacebook_IsConnected(void* facebook);
blErrorCode BlFacebook_GetFriends(void* facebook, BlFacebookFriendFunc callback, void* context);
void BlFacebook_ClearStoredSession(void* facebook);
const char* BlFacebook_GetMyRawId(void* facebook);
const char* BlFacebook_GetMyIdWithPrefix(void* facebook);
blErrorCode BlFacebook_PostToMyFeed(void* facebook, const char* message, const char* link, const char* caption,
                                    const char* name, const char* description, BlFacebookPostFunc callback,
                                    void* context);
blErrorCode BlFacebook_DoesUserLikeThing(void* facebook, const char* id, BlFacebookPostFunc callback, void* context);
int BlFacebook_ShowAppRequestDialog(void* facebook, const char* a, const char* b, const char* c, const char* d,
                                    const char* e, BlFacebookRequestFunc callback, void* context);
int BlFacebook_DoLogin(void* facebook, BlFacebookLoginFunc callback, void* context, int value);
void BlFacebook_Logout(void* facebook);
void BlFacebook_LaunchedWithRawUrl(void* facebook, const char* url);
