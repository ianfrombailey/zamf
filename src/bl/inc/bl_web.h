// queued web requests on a worker thread and remote constants, from bl_web.cpp.
#pragma once

#include "bl_http.h"
#include "bl_staticbuffer.h"

// the request kinds; a file fetch is 0.
enum blWebRequestType {
    kBlWebRequestGet = 1,
    kBlWebRequestPost = 2,
    kBlWebRequestDelete = 3,
    kBlWebRequestPut = 4,
};

struct blWebInterfaceSetupStruct {
    u32 stringTableSize; // 0x0
    u32 queueSize; // 0x4
    u32 staticBufferSize; // 0x8
    int timeout; // 0xc
    u32 maxRemoteConstants; // 0x10
    char facebookAppId[0x80]; // 0x14
};
CHECK_SIZE(blWebInterfaceSetupStruct, 0x94);

// copied into the request and given back to the callback. the remote constants request keeps the interface in
// values[8].
struct blWebRequestUserData {
    void* values[10];
};
CHECK_SIZE(blWebRequestUserData, 0x28);

typedef void (*BlWebRequestFunc)(blHttpResponseInfo& info, blWebRequestUserData* userData);

void BlWebInterfaceSetDefaults(blWebInterfaceSetupStruct* setup);
void* BlWebInterface_Create(const blWebInterfaceSetupStruct& setup, const char** a, const char** b, u32 count);
void* BlWebInterface_CreateFB(void* web, void* facebook);
blErrorCode BlWebInterface_CancelPendingRequests(void* web);
blErrorCode BlWebInterface_Destroy(void* web);
int BlWebFetchFile(void* web, const char* url, const char* path, BlWebRequestFunc callback,
                   blWebRequestUserData& userData, BlHttpReadBytesFunc readBytes, void* readBytesContext, u32 value);
int BlWebRESTRequest(void* web, void* mutex, const char* url, blWebRequestType type, char* body, u32 bodySize,
                     BlWebRequestFunc callback, blWebRequestUserData& userData, const char* extra,
                     blStaticBuffer* staticBuffer, FILE* log);
int BlWebRESTRequestWithStream(void* web, void* mutex, const char* url, blWebRequestType type, BlHttpBodyFunc body,
                               u32 bodySize, void* bodyContext, BlWebRequestFunc callback,
                               blWebRequestUserData& userData, const char* extra, FILE* log);
int BlWeb_UpdateRemoteConstantsFromString(void* web, const char* text);
int BlWeb_UpdateRemoteConstantsFromJSONLibNode(void* web, void* node);
f32 BlWeb_RemoteConstFloatVal(void* web, u32 hash, f32 fallback);
u32 BlWeb_RemoteConstUIntVal(void* web, u32 hash, u32 fallback);
int BlWeb_RemoteConstIntVal(void* web, u32 hash, f32 fallback);
const char* BlWeb_RemoteConstStringVal(void* web, u32 hash, const char* fallback);
int BlWeb_UpdateRemoteConstantsFromURL(void* web, const char* url, void* mutex);
u32 BlWeb_RemoteConstantCount(void* web);
void* BlWeb_GetFacebookMgr(void* web);
void* BlWeb_GetGamecenterMgr(void* web);
void* BlWeb_GetTwitterMgr(void* web);
int BlWeb_ReportIssue(void* web, const char* url, const char* path, const char* desc, const char* category,
                      const char* email, const char** keys, const char** values, BlWebRequestFunc callback,
                      blWebRequestUserData& userData);
