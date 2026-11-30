#include "bl_web.h"

#include "bl_mutex.h"

#include "bl_debug.h"
#include "bl_facebook.h"
#include "bl_file.h"
#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_permdata.h"
#include "bl_stringtable.h"
#include "libjson.h"

#include <cstdlib>
#include <pthread.h>
#include <unistd.h>

// from bl_app.cpp (game side).
const char* BlGetAppName();
const char* BlGetAppVersion();
const char* BlGetDeviceID();
u32 BlGetAppVersionAsEncodedUInt();
// bl_platform_unplaced.cpp
void* BlPlatform_CreateAutoReleasePool();
void BlPlatform_DeleteAutoReleasePool(void* pool);

// "BLRC"
static const u32 kRemoteConstsMagic = 0x43524c42;

enum {
    kRemoteConstInt = 1,
    kRemoteConstUInt = 2,
    kRemoteConstFloat = 3,
    kRemoteConstString = 4,
};

struct SRemoteConst {
    u32 hash; // 0x0
    int type; // 0x4
    union {
        int i;
        u32 u;
        f32 f;
        const char* s;
    } value; // 0x8
    u32 liveTime; // 0xc
    u32 expiry; // 0x10
    u32 created; // 0x14
};
CHECK_SIZE(SRemoteConst, 0x18);

// how a queued request gives its body.
enum {
    kWebBodyNone = 0,
    kWebBodyData = 1,
    kWebBodyStream = 2,
};

// one queued request; type 0 fetches into a file.
struct SWebRequest {
    int type; // 0x0
    char host[0x204]; // 0x4
    char resource[0x100]; // 0x208
    char path[0x204]; // 0x308
    BlWebRequestFunc callback; // 0x50c
    blWebRequestUserData userData; // 0x510
    u8* body; // 0x538
    u32 bodySize; // 0x53c
    char md5[0x21]; // 0x540
    char hasBody[0x23]; // 0x561
    BlHttpReadBytesFunc readBytes; // 0x584
    void* readBytesContext; // 0x588
    int bodyMode; // 0x58c
    void* bodyContext; // 0x590
    BlHttpBodyFunc bodyCallback; // 0x594
    void* callbackMutex; // 0x598
    blStaticBuffer* staticBuffer; // 0x59c
    u32 value; // 0x5a0
    int https; // 0x5a4
};
CHECK_OFFSET(SWebRequest, callback, 0x50c);
CHECK_OFFSET(SWebRequest, readBytes, 0x584);
CHECK_SIZE(SWebRequest, 0x5a8);

struct SWebInterface {
    void* http; // 0x0
    u8* responseBuffer; // 0x4
    int running; // 0x8
    pthread_t* thread; // 0xc
    SWebRequest* queue; // 0x10
    u32 queueRead; // 0x14
    u32 queueWrite; // 0x18
    void* mutex; // 0x1c
    void* gameCenter; // 0x20
    void* facebook; // 0x24
    void* twitter; // 0x28
    blWebInterfaceSetupStruct setup; // 0x2c
    blStaticBuffer staticBuffer; // 0xc4
    void* autoReleasePool; // 0xd8
    u32 remoteConstCount; // 0xdc
    SRemoteConst* remoteConsts; // 0xe0
    blStringTable strings; // 0xe4
    char* reportCursor; // 0xf8
};
CHECK_OFFSET(SWebInterface, setup, 0x2c);
CHECK_OFFSET(SWebInterface, staticBuffer, 0xc4);
CHECK_SIZE(SWebInterface, 0xfc);

// 001456b4: an empty inline from bl_gamecenter.
inline blErrorCode BlGameCenter_Destroy(void* gameCenter)
{
    return kBlErrorSuccess;
}

// 001456c0: an empty inline from bl_twitter.
inline blErrorCode BlTwitter_Destroy(void* twitter)
{
    return kBlErrorSuccess;
}

// 001456cc
void BlWebInterfaceSetDefaults(blWebInterfaceSetupStruct* setup)
{
    setup->stringTableSize = 0x1000;
    setup->queueSize = 0x100;
    setup->staticBufferSize = 0x1e000;
    setup->timeout = 3000;
    setup->maxRemoteConstants = 0x80;
    BlMemZero(setup->facebookAppId, sizeof(setup->facebookAppId));
}

// 0014570c: from the static buffer when it fits, else from the heap.
static u8* L_ReserveBuffer(SWebInterface* web, u32 size, u32 line, const char* file)
{
    u8* data = nullptr;
    if (size <= BlStaticBuffer_GetMaxPossibleAlloc(&web->staticBuffer))
        data = BlStaticBuffer_AllocInt(&web->staticBuffer, size, file, line);
    if (data == nullptr)
        data = static_cast<u8*>(malloc(size));
    BlMemZero(data, size);
    return data;
}

// 00145774
static void L_ReleaseBuffer(SWebInterface* web, u8* data)
{
    if (data == nullptr)
        return;
    if (!BlStaticBuffer_OwnsBlock(&web->staticBuffer, data)) {
        if (data != nullptr)
            free(data);
    } else {
        BlStaticBuffer_Release(&web->staticBuffer, data);
    }
}

// 001457c8: the http realloc callback, doubles the response buffer.
static u8* L_GrowResponseBuffer(u8* buffer, u32 size, u32* newSize, void* context)
{
    SWebInterface* web = static_cast<SWebInterface*>(context);
    u8* grown = L_ReserveBuffer(web, size << 1, __LINE__, __FILE__);
    if (grown == nullptr)
        return nullptr;
    memcpy(grown, buffer, size);
    *newSize = size << 1;
    L_ReleaseBuffer(web, buffer);
    web->responseBuffer = grown;
    return grown;
}

// calls the request's callback under its mutex.
static void L_CallBack(SWebRequest* request, blHttpResponseInfo& info)
{
    if (request->callbackMutex != nullptr)
        BlMutex_Lock(request->callbackMutex);
    if (request->callback != nullptr)
        request->callback(info, &request->userData);
    if (request->callbackMutex != nullptr)
        BlMutex_Unlock(request->callbackMutex);
}

// 00145838: runs the request at the queue head.
static void L_ProcessRequest(SWebInterface* web)
{
    BlMutex_Lock(web->mutex);
    SWebRequest* request = &web->queue[web->queueRead];
    BlMutex_Unlock(web->mutex);
    BlHttpRequest_SetHost(web->http, request->host);
    BlHttpRequest_SetResource(web->http, request->resource);
    BlHttpRequest_SetUseHttps(web->http, request->https);
    BlHttpRequest_SetReadBytesCallback(web->http, request->readBytes, request->readBytesContext);
    blHttpResponseInfo info;
    BlMemZero(&info, sizeof(info));
    SHeader headers[2];
    headers[0].name = "X-BlammoApp-Md5";
    headers[0].value = request->md5;
    headers[1].name = "X-BlammoApp-HT";
    headers[1].value = request->hasBody;
    BlHttpRequest_SetExtraRequestHeaders(web->http, headers, 2);
    if (request->type == 0) {
        BlHttpRequest_SetMethod(web->http, kBlHttpGet);
        BlHttpRequest_SetRequestBodyData(web->http, request->bodySize, request->body);
        u32 offset = 0;
        void* file;
        if (!BlFileMgr_FileExists(request->path, 1)) {
            file = BlFile_Open(request->path, kBlFileOpenWrite);
        } else {
            offset = BlFile_GetSize(request->path);
            file = BlFile_Open(request->path, kBlFileOpenAppend);
        }
        blErrorCode result = BlHttpRequest_ExecuteWithFileOutput(web->http, &info, file, offset);
        BlFile_Close(file);
        if (result == kBlErrorNetworkTimedOut)
            info.status = 5002;
        else if (result != kBlErrorSuccess)
            info.status = 5100;
        L_CallBack(request, info);
    } else if (request->type == kBlWebRequestGet || request->type == kBlWebRequestPost ||
               request->type == kBlWebRequestPut || request->type == kBlWebRequestDelete) {
        web->responseBuffer = L_ReserveBuffer(web, 0x4000, __LINE__, __FILE__);
        if (web->responseBuffer == nullptr)
            return;
        if (request->type == kBlWebRequestGet)
            BlHttpRequest_SetMethod(web->http, kBlHttpGet);
        else if (request->type == kBlWebRequestPost)
            BlHttpRequest_SetMethod(web->http, kBlHttpPost);
        else if (request->type == kBlWebRequestDelete)
            BlHttpRequest_SetMethod(web->http, kBlHttpDelete);
        else if (request->type == kBlWebRequestPut)
            BlHttpRequest_SetMethod(web->http, kBlHttpPut);
        blErrorCode result = kBlErrorSuccess;
        if (request->bodyMode == kWebBodyData) {
            if (request->body != nullptr)
                BlHttpRequest_SetRequestBodyData(web->http, request->bodySize, request->body);
            result = BlHttpRequest_Execute(web->http, &info, web->responseBuffer, 0x4000, L_GrowResponseBuffer, web);
        } else if (request->bodyMode == kWebBodyStream) {
            if (request->bodyCallback != nullptr)
                BlHttpRequest_SetRequestBodyDataCallback(web->http, request->bodyCallback, request->bodyContext,
                                                         request->bodySize);
            result = BlHttpRequest_Execute(web->http, &info, web->responseBuffer, 0x4000, L_GrowResponseBuffer, web);
        } else if (request->bodyMode == kWebBodyNone) {
            BlHttpRequest_SetRequestBodyData(web->http, 0, nullptr);
            result = BlHttpRequest_Execute(web->http, &info, web->responseBuffer, 0x4000, L_GrowResponseBuffer, web);
        }
        if (result == kBlErrorNetworkTimedOut)
            info.status = 5002;
        else if (result != kBlErrorSuccess)
            info.status = 5100;
        if (request->body != nullptr)
            L_ReleaseBuffer(web, request->body);
        if (web->running != 0)
            L_CallBack(request, info);
        L_ReleaseBuffer(web, web->responseBuffer);
    }
    if (web->running != 0) {
        BlMutex_Lock(web->mutex);
        web->queueRead++;
        web->queueRead = web->queueRead % web->setup.queueSize;
        BlMutex_Unlock(web->mutex);
    }
}

// 00145d24: the worker thread, polls the queue every 200 ms.
static void* L_WorkerThread(void* context)
{
    SWebInterface* web = static_cast<SWebInterface*>(context);
    web->autoReleasePool = BlPlatform_CreateAutoReleasePool();
    while (web->running != 0) {
        BlMutex_Lock(web->mutex);
        if (web->queueWrite == web->queueRead) {
            BlMutex_Unlock(web->mutex);
            usleep(200000);
        } else {
            BlMutex_Unlock(web->mutex);
            L_ProcessRequest(web);
        }
    }
    BlPlatform_DeleteAutoReleasePool(web->autoReleasePool);
    return nullptr;
}

// 00145da0: stops the worker and drops the queue.
blErrorCode BlWebInterface_CancelPendingRequests(void* handle)
{
    SWebInterface* web = static_cast<SWebInterface*>(handle);
    if (web->thread == nullptr)
        return kBlErrorBadOperation;
    BlMutex_Lock(web->mutex);
    web->running = 0;
    pthread_join(*web->thread, nullptr);
    if (web->thread != nullptr)
        free(web->thread);
    web->thread = nullptr;
    web->queueRead = 0;
    web->queueWrite = 0;
    BlStaticBuffer_ReleaseAll(&web->staticBuffer);
    BlMutex_Unlock(web->mutex);
    return kBlErrorSuccess;
}

// 00145e14
blErrorCode BlWebInterface_Destroy(void* handle)
{
    SWebInterface* web = static_cast<SWebInterface*>(handle);
    BlWebInterface_CancelPendingRequests(web);
    if (web->thread != nullptr)
        free(web->thread);
    BlStaticBuffer_Free(&web->staticBuffer);
    if (web->queue != nullptr)
        free(web->queue);
    if (web->remoteConsts != nullptr)
        free(web->remoteConsts);
    BlStringTable_Free(&web->strings);
    BlHttpRequest_Destroy(web->http);
    BlTwitter_Destroy(web->twitter);
    web->twitter = nullptr;
    BlFacebook_Destroy(web->facebook);
    web->facebook = nullptr;
    BlGameCenter_Destroy(web->gameCenter);
    web->gameCenter = nullptr;
    if (web != nullptr)
        free(web);
    return kBlErrorSuccess;
}

// 00145ec4: remembers the version once the device info was taken.
static void L_OnDeviceInfoSent(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    if (info.status == 200)
        BlPermData_SetUInt(BlHash("__bl__lastrecversion"), BlGetAppVersionAsEncodedUInt());
}

// 00145f00: sends the device model once per app version.
static void L_SendDeviceInfo(SWebInterface* web)
{
    char model[256];
    char url[2048];
    blWebRequestUserData userData;
    if (BlGetAppVersionAsEncodedUInt() != BlPermData_GetUInt(BlHash("__bl__lastrecversion"))) {
        const char* app = BlGetAppName();
        BlGetDeviceModelName(model, sizeof(model));
        const char* version = BlGetAppVersion();
        BlStrCpy(url, "http://stardom.blammoservers.com/devinf.php", sizeof(url));
        BlAddParamToUrl(1, url, "i", "Android", sizeof(url));
        BlAddParamToUrl(0, url, "o", "vTBD", sizeof(url));
        BlAddParamToUrl(0, url, "m", model, sizeof(url));
        BlAddParamToUrl(0, url, "a", app, sizeof(url));
        BlAddParamToUrl(0, url, "v", version, sizeof(url));
        BlMemZero(&userData, sizeof(userData));
        BlWebRESTRequest(web, nullptr, url, kBlWebRequestGet, nullptr, 0, L_OnDeviceInfoSent, userData, nullptr,
                         nullptr, nullptr);
    }
}

// 00146084: loads the remote constants saved by the last update. the count is one byte of a u32.
static void L_LoadRemoteConsts(SWebInterface* web)
{
    char path[256];
    BlFileMgr_GetDownloadCachePath(path, sizeof(path), nullptr);
    BlStrCat(path, "/blsys_remotesonsts.blrc", sizeof(path));
    if (!BlFileMgr_FileExists(path, 1))
        return;
    void* buffer = BlMutableBuffer_Create(web->setup.stringTableSize +
                                              web->setup.maxRemoteConstants * sizeof(SRemoteConst) + 4,
                                          &web->staticBuffer);
    if (BlFileMgr_LoadBlFile(path, kRemoteConstsMagic, BlGetAppVersionAsEncodedUInt(), buffer, nullptr) ==
        kBlErrorSuccess) {
        const u8* data = BlMutableBuffer_GetData(buffer);
        u8 count = *data;
        data += 4;
        for (u32 i = 0; i < count && i < web->setup.maxRemoteConstants; i++) {
            BlMemCpy(&web->remoteConsts[i], data, sizeof(SRemoteConst));
            data += sizeof(SRemoteConst);
            web->remoteConstCount++;
        }
        BlStringTable_Free(&web->strings);
        BlStringTable_SerializeIntoNewData(&web->strings, data, nullptr);
        for (u32 i = 0; i < web->remoteConstCount; i++) {
            if (web->remoteConsts[i].type == kRemoteConstString)
                web->remoteConsts[i].value.s = BlStringTable_RemapString(&web->strings, web->remoteConsts[i].value.s);
        }
    }
    BlMutableBuffer_Destroy(buffer);
}

// 00146260: the extra arguments are not used.
void* BlWebInterface_Create(const blWebInterfaceSetupStruct& setup, const char** a, const char** b, u32 count)
{
    char name[32];
    SWebInterface* web = static_cast<SWebInterface*>(malloc(sizeof(SWebInterface)));
    BlMemZero(web, sizeof(SWebInterface));
    memcpy(&web->setup, &setup, sizeof(blWebInterfaceSetupStruct));
    BlStrPrintf(__FILE__, __LINE__, name, 0x1f, "/bl_web_network_queue_%s", BlGetAppName());
    web->mutex = BlMutex_Create(name);
    web->http = BlHttpRequest_Create(0x1000, 0, nullptr);
    web->running = 1;
    web->queue = static_cast<SWebRequest*>(malloc(web->setup.queueSize * sizeof(SWebRequest)));
    web->queueWrite = 0;
    web->queueRead = web->queueWrite;
    BlStaticBuffer_Init(&web->staticBuffer, setup.staticBufferSize);
    BlHttpRequest_SetTimeout(web->http, setup.timeout);
    web->twitter = nullptr;
    web->gameCenter = nullptr;
    web->facebook = BlFacebook_Create(web->setup.facebookAppId);
    web->remoteConsts = static_cast<SRemoteConst*>(malloc(web->setup.maxRemoteConstants * sizeof(SRemoteConst)));
    web->remoteConstCount = 0;
    BlStringTable_Init(&web->strings, web->setup.stringTableSize, nullptr);
    L_LoadRemoteConsts(web);
    L_SendDeviceInfo(web);
    web->reportCursor = nullptr;
    return web;
}

// 001463d0
void* BlWebInterface_CreateFB(void* handle, void* facebook)
{
    SWebInterface* web = static_cast<SWebInterface*>(handle);
    if (facebook == nullptr)
        web->facebook = BlFacebook_Create(web->setup.facebookAppId);
    else
        web->facebook = facebook;
    return web->facebook;
}

// 00146408: copies request into the queue, starting the worker on first use. on a failed buffer or a full queue
// it returns with the mutex still locked, as in the original.
static bool L_QueueRequest(SWebInterface* web, SWebRequest* request, const void* body, u32 bodySize)
{
    if (web->thread == nullptr) {
        web->thread = static_cast<pthread_t*>(malloc(sizeof(pthread_t)));
        web->running = 1;
        pthread_create(web->thread, nullptr, L_WorkerThread, web);
    }
    BlMutex_Lock(web->mutex);
    request->body = nullptr;
    if (body != nullptr) {
        request->body = L_ReserveBuffer(web, bodySize, __LINE__, __FILE__);
        if (request->body == nullptr)
            return false;
        BlMemZero(request->body, bodySize);
        BlMemCpy(request->body, body, bodySize);
        request->bodySize = bodySize;
    }
    u32 next = (web->queueWrite + 1) % web->setup.queueSize;
    if (next == web->queueRead)
        return false;
    memcpy(&web->queue[web->queueWrite], request, sizeof(SWebRequest));
    web->queueWrite++;
    web->queueWrite = web->queueWrite % web->setup.queueSize;
    BlMutex_Unlock(web->mutex);
    return true;
}

// 0014670c: feeds bytes to an md5 in 64 byte blocks.
static void L_Md5Update(const void* data, u32 size, u32* blockUsed, u32* block, u32* hash)
{
    u32 chunk = BlMin(size, 0x40 - *blockUsed);
    u32 done = 0;
    const u8* p = static_cast<const u8*>(data);
    u32 left = size;
    while (left != 0) {
        memcpy(reinterpret_cast<u8*>(block) + *blockUsed, p, chunk);
        p += chunk;
        *blockUsed += chunk;
        done += chunk;
        if (*blockUsed == 0x40) {
            BlMd5_ProcessBlock(block, hash);
            *blockUsed = 0;
        }
        left -= chunk;
        chunk = BlMin(size - done, 0x40 - *blockUsed);
    }
}

// 001467c0: the md5 of resource, extra, body, device id, app name and version, and whether there is a body.
static void L_SignRequest(SWebRequest* request, const void* body, u32 bodySize, const char* resource,
                          const char* extra)
{
    u32 hash[4];
    u32 block[16];
    BlMd5_InitHash(hash);
    u32 blockUsed = 0;
    u32 total = 0;
    u32 length = BlStrLen(resource);
    L_Md5Update(resource, length, &blockUsed, block, hash);
    total += length;
    if (extra != nullptr) {
        length = BlStrLen(extra);
        L_Md5Update(extra, length, &blockUsed, block, hash);
        total += length;
    }
    if (body == nullptr) {
        BlStrPrintf(__FILE__, __LINE__, request->hasBody, 0x20, "0");
    } else {
        BlStrPrintf(__FILE__, __LINE__, request->hasBody, 0x20, "1");
        if (bodySize != 0) {
            L_Md5Update(body, bodySize, &blockUsed, block, hash);
            total += bodySize;
        }
    }
    const char* text = BlGetDeviceID();
    length = BlStrLen(text);
    L_Md5Update(text, length, &blockUsed, block, hash);
    total += length;
    text = BlGetAppName();
    length = BlStrLen(text);
    L_Md5Update(text, length, &blockUsed, block, hash);
    total += length;
    text = BlGetAppVersion();
    length = BlStrLen(text);
    L_Md5Update(text, length, &blockUsed, block, hash);
    total += length;
    BlMd5_Finalize(block, hash, blockUsed, total);
    BlMakeNiceMd5(reinterpret_cast<const u8*>(hash), request->md5);
}

// 00146544: queues a download into path, resumed from the end of the file when it exists.
int BlWebFetchFile(void* web, const char* url, const char* path, BlWebRequestFunc callback,
                   blWebRequestUserData& userData, BlHttpReadBytesFunc readBytes, void* readBytesContext, u32 value)
{
    SWebRequest request;
    BlMemZero(&request, sizeof(request));
    request.type = 0;
    if (BlHttpRequest_ParseURL(url, request.host, request.resource, 0x100, &request.https) == 0)
        return 0;
    request.bodyMode = kWebBodyNone;
    BlStrCpy(request.path, path, sizeof(request.path));
    request.userData = userData;
    request.readBytesContext = readBytesContext;
    request.readBytes = readBytes;
    request.value = value;
    request.callback = callback;
    L_SignRequest(&request, nullptr, 0, request.resource, nullptr);
    return L_QueueRequest(static_cast<SWebInterface*>(web), &request, nullptr, 0);
}

// 00146974: a GET never sends the body. the log file is not used.
int BlWebRESTRequest(void* web, void* mutex, const char* url, blWebRequestType type, char* body, u32 bodySize,
                     BlWebRequestFunc callback, blWebRequestUserData& userData, const char* extra,
                     blStaticBuffer* staticBuffer, FILE* log)
{
    char* sendBody = nullptr;
    if (type != kBlWebRequestGet)
        sendBody = body;
    SWebRequest request;
    BlMemZero(&request, sizeof(request));
    request.type = type;
    if (BlHttpRequest_ParseURL(url, request.host, request.resource, 0x100, &request.https) == 0)
        return 0;
    request.bodyMode = sendBody != nullptr ? kWebBodyData : kWebBodyNone;
    request.userData = userData;
    request.callback = callback;
    request.staticBuffer = staticBuffer;
    request.callbackMutex = mutex;
    // the original measures both strings and drops the lengths
    strlen(request.resource);
    if (extra != nullptr)
        BlStrLen(extra);
    request.readBytesContext = nullptr;
    request.readBytes = nullptr;
    L_SignRequest(&request, sendBody, bodySize, request.resource, extra);
    return L_QueueRequest(static_cast<SWebInterface*>(web), &request, sendBody, bodySize);
}

// 00146bdc: the request is not cleared first, so unset members are stack garbage as in the original.
int BlWebRESTRequestWithStream(void* web, void* mutex, const char* url, blWebRequestType type, BlHttpBodyFunc body,
                               u32 bodySize, void* bodyContext, BlWebRequestFunc callback,
                               blWebRequestUserData& userData, const char* extra, FILE* log)
{
    SWebRequest request;
    request.type = type;
    if (BlHttpRequest_ParseURL(url, request.host, request.resource, 0x100, &request.https) == 0)
        return 0;
    request.bodyMode = kWebBodyStream;
    request.userData = userData;
    request.callback = callback;
    request.staticBuffer = nullptr;
    request.readBytesContext = nullptr;
    request.readBytes = nullptr;
    request.body = nullptr;
    request.bodyCallback = body;
    request.bodyContext = bodyContext;
    request.bodySize = bodySize;
    request.callbackMutex = mutex;
    L_SignRequest(&request, nullptr, 0, request.resource, extra);
    return L_QueueRequest(static_cast<SWebInterface*>(web), &request, nullptr, 0);
}

// 00146e28
int BlWeb_UpdateRemoteConstantsFromString(void* handle, const char* text)
{
    SWebInterface* web = static_cast<SWebInterface*>(handle);
    if (!json_is_valid(text))
        return 0;
    web->remoteConstCount = 0;
    BlStringTable_Reset(&web->strings);
    JSONNODE* root = json_parse(text);
    if (root == nullptr)
        return 0;
    JSONNODE* consts = json_get(root, "consts");
    if (consts == nullptr)
        return 0;
    return BlWeb_UpdateRemoteConstantsFromJSONLibNode(web, consts);
}

// 00146ea8: reads the constants array, then saves it to the download cache.
int BlWeb_UpdateRemoteConstantsFromJSONLibNode(void* handle, void* node)
{
    SWebInterface* web = static_cast<SWebInterface*>(handle);
    char path[256];
    u8 data[0x4004];
    if (node == nullptr)
        return 0;
    web->remoteConstCount = 0;
    BlStringTable_Reset(&web->strings);
    u32 count = 0;
    JSONNODE* list = static_cast<JSONNODE*>(node);
    JSONNODE* item;
    for (u32 i = 0; i < web->setup.maxRemoteConstants && (item = json_at(list, i)) != nullptr; i++) {
        JSONNODE* name = json_get(item, "name");
        JSONNODE* type = json_get(item, "type");
        JSONNODE* value = json_get(item, "value");
        JSONNODE* stringValue = json_get(item, "string_val");
        JSONNODE* liveTime = json_get(item, "livetime");
        JSONNODE* expiry = json_get(item, "expiry");
        JSONNODE* created = json_get(item, "created");
        if (name == nullptr || type == nullptr || created == nullptr || value == nullptr)
            continue;
        SRemoteConst& entry = web->remoteConsts[count];
        json_char* nameText = json_as_string(name);
        entry.hash = BlHash(nameText);
        json_free(nameText);
        json_char* typeText = json_as_string(type);
        if (BlStrCmp(typeText, "int") == 0) {
            entry.type = kRemoteConstInt;
            entry.value.i = static_cast<int>(json_as_int(value));
        } else if (BlStrCmp(typeText, "uint") == 0) {
            entry.type = kRemoteConstUInt;
            entry.value.u = static_cast<u32>(json_as_int(value));
        } else if (BlStrCmp(typeText, "float") == 0) {
            entry.type = kRemoteConstFloat;
            entry.value.f = static_cast<f32>(json_as_float(value));
        } else if (BlStrCmp(typeText, "string") == 0) {
            json_char* text = json_as_string(stringValue);
            entry.type = kRemoteConstString;
            entry.value.s = BlStringTable_AddString(&web->strings, text, 0);
            json_free(text);
        } else {
            json_free(typeText);
            continue;
        }
        entry.liveTime = liveTime == nullptr ? 0 : static_cast<u32>(json_as_int(liveTime));
        entry.expiry = expiry == nullptr ? 0 : static_cast<u32>(json_as_int(expiry));
        entry.created = created == nullptr ? 0 : static_cast<u32>(json_as_int(created));
        count++;
        web->remoteConstCount++;
        json_free(typeText);
    }
    BlFileMgr_GetDownloadCachePath(path, sizeof(path), nullptr);
    BlStrCat(path, "/blsys_remotesonsts.blrc", sizeof(path));
    // the count is stored as one byte with three bytes of stack after it
    data[0] = static_cast<u8>(web->remoteConstCount);
    u8* p = data + 4;
    u32 size = 4;
    BlMemCpy(p, web->remoteConsts, web->remoteConstCount * sizeof(SRemoteConst));
    size += web->remoteConstCount * sizeof(SRemoteConst);
    p += web->remoteConstCount * sizeof(SRemoteConst);
    u32 written = 0;
    BlStringTable_SerializeOut(&web->strings, p, 0x4000, &written);
    size += written;
    BlFileMgr_SaveBlFile(path, kRemoteConstsMagic, BlGetAppVersionAsEncodedUInt(), data, size, 0, 1, nullptr);
    for (u32 i = 0; i < web->remoteConstCount; i++) {
        if (web->remoteConsts[i].type == kRemoteConstString)
            web->remoteConsts[i].value.s = BlStringTable_RemapString(&web->strings, web->remoteConsts[i].value.s);
    }
    return 1;
}

// 001473fc: the remote constants reply; userData values[8] is the interface.
static void L_OnRemoteConsts(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    if (info.status == 200 && userData != nullptr)
        BlWeb_UpdateRemoteConstantsFromString(userData->values[8], reinterpret_cast<const char*>(info.body));
}

// 0014742c: a live constant with this hash: not expired and past its live time.
static SRemoteConst* L_FindRemoteConst(SWebInterface* web, u32 hash)
{
    for (u32 i = 0; i < web->remoteConstCount; i++) {
        SRemoteConst& entry = web->remoteConsts[i];
        if (entry.hash == hash &&
            (BlSecondsSince1970(0) < entry.expiry || entry.expiry == 0) && entry.liveTime < BlSecondsSince1970(0))
            return &entry;
    }
    return nullptr;
}

// 001474f0
f32 BlWeb_RemoteConstFloatVal(void* web, u32 hash, f32 fallback)
{
    SRemoteConst* entry = L_FindRemoteConst(static_cast<SWebInterface*>(web), hash);
    if (entry != nullptr && entry->type == kRemoteConstFloat)
        return entry->value.f;
    return fallback;
}

// 0014752c
u32 BlWeb_RemoteConstUIntVal(void* web, u32 hash, u32 fallback)
{
    SRemoteConst* entry = L_FindRemoteConst(static_cast<SWebInterface*>(web), hash);
    if (entry != nullptr && entry->type == kRemoteConstUInt)
        return entry->value.u;
    return fallback;
}

// 00147568: the fallback is a float.
int BlWeb_RemoteConstIntVal(void* web, u32 hash, f32 fallback)
{
    SRemoteConst* entry = L_FindRemoteConst(static_cast<SWebInterface*>(web), hash);
    if (entry == nullptr || entry->type != kRemoteConstInt)
        return static_cast<int>(fallback);
    return entry->value.i;
}

// 001475a8
const char* BlWeb_RemoteConstStringVal(void* web, u32 hash, const char* fallback)
{
    SRemoteConst* entry = L_FindRemoteConst(static_cast<SWebInterface*>(web), hash);
    if (entry != nullptr && entry->type == kRemoteConstString)
        return entry->value.s;
    return fallback;
}

// 001475e4: the interface is not put in the user data, so the reply is never applied.
int BlWeb_UpdateRemoteConstantsFromURL(void* web, const char* url, void* mutex)
{
    blWebRequestUserData userData;
    BlMemZero(&userData, sizeof(userData));
    return BlWebRESTRequest(web, mutex, url, kBlWebRequestGet, nullptr, 0, L_OnRemoteConsts, userData, nullptr,
                            nullptr, nullptr);
}

// 00147658
u32 BlWeb_RemoteConstantCount(void* web)
{
    return static_cast<SWebInterface*>(web)->remoteConstCount;
}

// 0014766c
void* BlWeb_GetFacebookMgr(void* web)
{
    return static_cast<SWebInterface*>(web)->facebook;
}

// 00147680
void* BlWeb_GetGamecenterMgr(void* web)
{
    return static_cast<SWebInterface*>(web)->gameCenter;
}

// 00147694
void* BlWeb_GetTwitterMgr(void* web)
{
    return static_cast<SWebInterface*>(web)->twitter;
}

// 001476a8: streams the report text. at the end the pointer is cleared before it is freed, so it leaks.
static u32 L_ReadReport(u32 size, u8* buffer, void* context)
{
    SWebInterface* web = static_cast<SWebInterface*>(context);
    if (web->reportCursor == nullptr)
        return 0;
    u32 count = BlMin(BlStrLen(web->reportCursor), size);
    if (count == 0)
        return 0;
    BlMemCpy(buffer, web->reportCursor, count);
    if (count < size) {
        web->reportCursor = nullptr;
        json_free(web->reportCursor);
    } else {
        web->reportCursor += size;
    }
    return count;
}

// 00147738: puts the report as json, with the file at path as binary data. the email entry takes the category.
int BlWeb_ReportIssue(void* handle, const char* url, const char* path, const char* desc, const char* category,
                      const char* email, const char** keys, const char** values, BlWebRequestFunc callback,
                      blWebRequestUserData& userData)
{
    SWebInterface* web = static_cast<SWebInterface*>(handle);
    JSONNODE* root = json_new(JSON_NODE);
    JSONNODE* metadata = nullptr;
    if (keys != nullptr) {
        for (; *keys != nullptr; keys++) {
            if (*values != nullptr) {
                if (metadata == nullptr) {
                    metadata = json_new(JSON_NODE);
                    json_set_name(metadata, "metadata");
                }
                json_push_back(metadata, json_new_a(*keys, *values));
            }
            values++;
        }
    }
    if (metadata != nullptr)
        json_push_back(root, metadata);
    if (desc != nullptr)
        json_push_back(root, json_new_a("desc", desc));
    if (category != nullptr)
        json_push_back(root, json_new_a("cat", category));
    if (email != nullptr)
        json_push_back(root, json_new_a("email", category));
    if (BlFileMgr_FileExists(path, 1)) {
        void* file = BlFile_Open(path, kBlFileOpenRead);
        if (file == nullptr)
            return 0;
        u32 size = BlFile_GetSize(file);
        u8* data = static_cast<u8*>(malloc(size));
        BlFile_Read(file, data, size);
        BlFile_Close(file);
        JSONNODE* node = json_new(JSON_NODE);
        json_set_name(node, "data");
        json_set_binary(node, data, size);
        json_push_back(root, node);
        if (data != nullptr)
            free(data);
    }
    web->reportCursor = json_write(root);
    json_delete(root);
    if (web->reportCursor == nullptr)
        return 0;
    return BlWebRESTRequestWithStream(web, nullptr, url, kBlWebRequestPut, L_ReadReport, BlStrLen(web->reportCursor),
                                      web, callback, userData, nullptr, nullptr);
}
