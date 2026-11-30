#include "bl_applogger.h"

#include "bl_debug.h"
#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_hashtable.h"
#include "bl_jsonprocessor.h"
#include "bl_mutablebuffer.h"
#include "bl_queue.h"
#include "bl_staticbuffer.h"
#include "bl_web.h"
#include "libjson.h"

#include <cstdlib>

// from bl_app.cpp (game side).
const char* BlGetAppVersion();
const char* BlGetDeviceID();
const char* BlGetDeviceLanguage();

struct SAppLogController {
    char appName[0x100]; // 0x0
    char appVersion[0x20]; // 0x100
    char logFile[0x204]; // 0x120: queue file in the documents folder
    void* web; // 0x324
    void* mutex; // 0x328
    blJSONProcessor* json; // 0x32c
    char host[0x100]; // 0x330
    char route[0x100]; // 0x430
    BlAppLogFunc callback; // 0x530
    void* context; // 0x534
    blHashTable<int, 4>* excluded; // 0x538: categories never logged
    blQueue<SAppLog, 128> pending; // 0x540
    blQueue<SAppLog, 128> sent; // 0x21d50: sent remotely, waiting for the server to confirm
    blStaticBuffer buffer; // 0x43560: log data
    u32 levels; // 0x43574
    u32 types; // 0x43578
    u32 lastSendTime; // 0x4357c
    int configured; // 0x43580
};
CHECK_OFFSET(SAppLogController, pending, 0x540);
CHECK_OFFSET(SAppLogController, sent, 0x21d50);
CHECK_OFFSET(SAppLogController, buffer, 0x43560);
CHECK_OFFSET(SAppLogController, configured, 0x43580);
CHECK_SIZE(SAppLogController, 0x43588);

// 003fe124
static const char* s_defaultLogFile = "blapplogger_queue.blal";

// 0010029c
[[maybe_unused]] static const char* L_GetDataContentTypeString()
{
    return "text/plain";
}

// 001002a8: drops the sent logs the server confirmed.
static void L_OnRemoteLogResponse(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    SAppLogController* logger = static_cast<SAppLogController*>(userData->values[8]);
    if (logger == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return;
    }
    if (info.status != 200) {
        BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
        return;
    }
    JSONNODE* root = json_parse(reinterpret_cast<const char*>(info.body));
    if (root == nullptr)
        return;
    JSONNODE* logged = json_get(root, "logged");
    if (logged == nullptr) {
        json_delete(root);
        return;
    }
    JSONNODE* item;
    for (int i = 0; (item = json_at(logged, i)) != nullptr; i++) {
        u32 identifier = static_cast<u32>(json_as_int(item));
        u32 count = logger->sent.GetNumItems();
        for (u32 j = 0; j < count; j++) {
            SAppLog* log = logger->sent.Peek();
            if (log->identifier == identifier) {
                logger->sent.Pop();
                if (logger->callback != nullptr)
                    logger->callback(1, log, logger->context);
                break;
            }
            logger->sent.CycleHead();
        }
    }
    json_delete(root);
}

// 00100400: the console print is compiled out.
static int L_ProcessConsoleLog(void* handle, const SAppLog* log)
{
    if (handle == nullptr || log == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return 0;
    }
    char date[0x80];
    BlMemZero(date, sizeof(date));
    BlDate_String(log->date, date, sizeof(date));
    BlStrLen(log->message);
    return 1;
}

// 00100484
static int L_ProcessBlackboxLog(void* handle, const SAppLog* log)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr || log == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return 0;
    }
    char date[0x80];
    char text[0x800];
    BlMemZero(date, sizeof(date));
    BlDate_String(log->date, date, sizeof(date));
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "BlApplicationLogger Log: %s - %s (%u - %s)", logger->appName,
                logger->appVersion, log->category, date);
    if (BlStrLen(log->message) != 0) {
        BlStrCat(text, ": ", sizeof(text));
        BlStrCat(text, log->message, sizeof(text));
    }
    BlAckBox_Record(text);
    return 1;
}

// 001005a0: adds the log to the batch being built.
static int L_ProcessIndividualRemoteLog(void* handle, const SAppLog* log)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr || log == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return 0;
    }
    char date[0x80];
    char model[0x80];
    BlMemZero(date, sizeof(date));
    BlDate_String(log->date, date, sizeof(date));
    BlGetDeviceModelName(model, sizeof(model));
    blJSONProcessor* json = logger->json;
    json->OpenJNode("");
    logger->json->PushJNode("app_name", logger->appName);
    logger->json->PushJNode("app_version", logger->appVersion);
    logger->json->PushJNode("identifier", log->identifier);
    logger->json->PushJNode("datestamp", date);
    logger->json->PushJNode("timestamp", log->seconds);
    logger->json->PushJNode("logtype", log->type);
    logger->json->PushJNode("loglevel", log->level);
    logger->json->PushJNode("category", log->category);
    logger->json->OpenJNode("os");
    logger->json->PushJNode("name", BlGetOSName());
    logger->json->PushJNode("version", BlGetOSVersion());
    logger->json->PushJNode("language", BlGetDeviceLanguage());
    logger->json->CloseJNode();
    logger->json->OpenJNode("device");
    logger->json->PushJNode("model", model);
    logger->json->PushJNode("id", BlGetDeviceID());
    logger->json->CloseJNode();
    if (BlStrLen(log->message) != 0)
        logger->json->PushJNode("message", static_cast<const char*>(log->message));
    if (log->data != nullptr) {
        logger->json->OpenJNode("event_data");
        logger->json->PushJNode("data", static_cast<const u8*>(log->data), log->dataSize);
        logger->json->CloseJNode();
    }
    logger->json->CloseJNode();
    return 1;
}

// 001008ac
static void L_SendRemoteLogBatch(void* handle)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return;
    }
    if (!logger->json->HasPendingNodes())
        return;
    char body[0x4000];
    char url[0x100];
    u32 size = logger->json->BuildJSON();
    BlStrCpy(body, logger->json->GetJSONOutput(), sizeof(body));
    BlStrPrintf(__FILE__, __LINE__, url, sizeof(url), "%s/%s", logger->host, logger->route);
    // the original sets only values 0, 8 and 9.
    blWebRequestUserData userData = {};
    userData.values[8] = logger;
    BlWebRESTRequest(logger->web, logger->mutex, url, kBlWebRequestPost, body, size, L_OnRemoteLogResponse, userData,
                     "", nullptr, nullptr);
}

// 00100a14
static bool L_IsLoggingLevelEnabled(void* handle, u32 level)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return false;
    }
    return (level & logger->levels) == level;
}

// 00100a60: with a sent queue, moves the processed logs from queue to it.
static void L_ProcessLogQueue(void* handle, blQueue<SAppLog, 128>* queue, blQueue<SAppLog, 128>* sent)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr || queue == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return;
    }
    logger->json->OpenJNode("root");
    logger->json->OpenJArray("logs");
    int remoteCount = 0;
    for (u32 i = 0; i < queue->GetNumItems(); i++) {
        SAppLog* log = queue->Peek();
        int ok = 1;
        if (!L_IsLoggingLevelEnabled(handle, log->level))
            continue;
        if (log->type & kAppLogTypeConsole)
            ok &= L_ProcessConsoleLog(handle, log);
        if (log->type & kAppLogTypeBlackbox)
            ok &= L_ProcessBlackboxLog(handle, log);
        if (log->type & kAppLogTypeRemote) {
            ok &= L_ProcessIndividualRemoteLog(handle, log);
            if (ok)
                remoteCount++;
            if (sent != nullptr) {
                logger->lastSendTime = BlSecondsSince1970(0);
                sent->Push(*log);
            }
        }
        if (sent != nullptr)
            queue->Pop();
        if (logger->callback != nullptr)
            logger->callback(ok, log, logger->context);
        // the original steps twice past a processed log.
        i++;
    }
    logger->json->CloseJArray();
    logger->json->CloseJNode();
    if (remoteCount != 0)
        L_SendRemoteLogBatch(logger);
    logger->json->DumpAllJSONNodes();
}

// 00100d30
static blErrorCode L_ProcessLogConfigJSON(SAppLogController* logger, void* root)
{
    JSONNODE* node = static_cast<JSONNODE*>(root);
    JSONNODE* appName = json_get(node, "app_name");
    JSONNODE* logFile = json_get(node, "app_logfile");
    JSONNODE* types = json_get(node, "enabled_logtypes");
    JSONNODE* levels = json_get(node, "enabled_loglevels");
    JSONNODE* excluded = json_get(node, "excluded_categories");
    JSONNODE* api = json_get(node, "API");
    if (appName == nullptr || types == nullptr || logFile == nullptr || levels == nullptr || excluded == nullptr ||
        api == nullptr)
        return kBlErrorBadData;
    BlStrCpy(logger->appName, json_as_string(appName), sizeof(logger->appName));
    BlStrCpy(logger->appVersion, BlGetAppVersion(), sizeof(logger->appVersion));
    BlStrCpy(logger->logFile, json_as_string(logFile), sizeof(logger->logFile));
    if (BlStrLen(logger->logFile) == 0)
        BlStrCpy(logger->logFile, s_defaultLogFile, sizeof(logger->logFile));
    JSONNODE* host = json_get(api, "host");
    JSONNODE* route = json_get(api, "route");
    if (host == nullptr || route == nullptr)
        return kBlErrorBadData;
    BlStrCpy(logger->host, json_as_string(host), sizeof(logger->host));
    BlStrCpy(logger->route, json_as_string(route), sizeof(logger->route));
    JSONNODE* item;
    for (int i = 0; (item = json_at(levels, i)) != nullptr; i++) {
        u32 hash = BlHash(json_as_string(item));
        // warnings and errors go to the type mask in the original.
        if (BlHash("information") == hash)
            logger->levels |= kAppLogLevelInformation;
        else if (BlHash("warnings") == hash)
            logger->types |= kAppLogLevelWarnings;
        else if (BlHash("errors") == hash)
            logger->types |= kAppLogLevelErrors;
    }
    for (int i = 0; (item = json_at(types, i)) != nullptr; i++) {
        u32 hash = BlHash(json_as_string(item));
        if (BlHash("console") == hash)
            logger->types |= kAppLogTypeConsole;
        else if (BlHash("blackbox") == hash)
            logger->types |= kAppLogTypeBlackbox;
        else if (BlHash("remote") == hash)
            logger->types |= kAppLogTypeRemote;
    }
    for (int i = 0; (item = json_at(excluded, i)) != nullptr; i++) {
        int value = 1;
        logger->excluded->SetItem(BlHash(json_as_string(item)), value);
    }
    return kBlErrorSuccess;
}

// 0010114c: loads the unconfirmed logs into the sent queue.
static blErrorCode L_SerializeInLogProcessingQueue(void* handle)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr)
        return kBlErrorBadHandle;
    char documents[0x204];
    char path[0x204];
    BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
    BlStrPrintf(__FILE__, __LINE__, path, sizeof(path), "%s/%s", documents, logger->logFile);
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    blErrorCode error = BlFileMgr_LoadBlFile(path, 0x4c414c42, 1, buffer, nullptr);
    if (error == kBlErrorSuccess) {
        BlStaticBuffer_ReleaseAll(&logger->buffer);
        u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
        u8* cursor = reinterpret_cast<u8*>(data + 1);
        // the buffer leaks on these returns.
        if (*data == 0)
            return kBlErrorSuccess;
        for (u32 i = 0; i < *data; i++) {
            SAppLog log;
            BlMemZero(&log, sizeof(log));
            memcpy(&log, cursor, sizeof(log));
            cursor += sizeof(log);
            if (BlStaticBuffer_GetMaxPossibleAlloc(&logger->buffer) < log.dataSize)
                return kBlErrorOutOfSpace;
            // without data the saved pointer is kept.
            if (log.dataSize != 0) {
                u8* copy = BlStaticBuffer_AllocInt(&logger->buffer, log.dataSize, __FILE__, __LINE__);
                if (copy != nullptr) {
                    BlMemCpy(copy, cursor, log.dataSize);
                    cursor += log.dataSize;
                    log.data = copy;
                }
            }
            logger->sent.Push(log);
        }
    }
    BlMutableBuffer_Destroy(buffer);
    return error;
}

// 00101460: saves the unconfirmed logs.
static blErrorCode L_SerializeOutLogProcessingQueue(void* handle)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr)
        return kBlErrorBadHandle;
    u32 size = 0;
    u32 count = logger->sent.GetNumItems();
    if (count == 0)
        return kBlErrorSuccess;
    size += 4;
    for (u32 i = 0; i < count; i++) {
        SAppLog* log = logger->sent.Peek();
        size += sizeof(SAppLog);
        if (log->data != nullptr)
            size += log->dataSize;
        logger->sent.CycleHead();
    }
    void* buffer = BlMutableBuffer_CreateInt(size, __FILE__, __LINE__, nullptr);
    BlMutableBuffer_AppendData(buffer, reinterpret_cast<const u8*>(&count), 4);
    for (u32 i = 0; i < count; i++) {
        SAppLog* log = logger->sent.Peek();
        u8* data = log->data;
        u32 dataSize = log->dataSize;
        BlMutableBuffer_AppendData(buffer, reinterpret_cast<const u8*>(log), sizeof(SAppLog));
        if (data != nullptr)
            BlMutableBuffer_AppendData(buffer, data, dataSize);
        logger->sent.CycleHead();
    }
    char documents[0x204];
    char path[0x204];
    BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
    BlStrPrintf(__FILE__, __LINE__, path, sizeof(path), "%s/%s", documents, logger->logFile);
    // the buffer is not destroyed.
    return BlFileMgr_SaveBlFile(path, 0x4c414c42, 1, BlMutableBuffer_GetData(buffer), size, 0, 1, nullptr);
}

// 00101650
void* BlAppLogger_Init(void* web, void* mutex, u32 bufferSize, BlAppLogFunc callback, void* context)
{
    SAppLogController* logger = static_cast<SAppLogController*>(malloc(sizeof(SAppLogController)));
    if (logger == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return nullptr;
    }
    // the block leaks on the error returns.
    if (bufferSize > 0x40000) {
        BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
        return nullptr;
    }
    if (web == nullptr || mutex == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return nullptr;
    }
    BlMemZero(logger, sizeof(SAppLogController));
    logger->mutex = mutex;
    logger->web = web;
    logger->levels = kAppLogLevelInformation | kAppLogLevelWarnings | kAppLogLevelErrors;
    logger->callback = callback;
    logger->context = context;
    logger->excluded = new blHashTable<int, 4>(0x20);
    logger->json = new blJSONProcessor();
    logger->pending.Clear();
    logger->sent.Clear();
    logger->lastSendTime = BlSecondsSince1970(1);
    blErrorCode error = BlStaticBuffer_Init(&logger->buffer, bufferSize);
    if (error != kBlErrorSuccess) {
        BlDebug_PushError(error, __FILE__, __LINE__, false);
        return nullptr;
    }
    logger->configured = 0;
    return logger;
}

// 001017fc
blErrorCode BlAppLogger_Free(void* handle)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr)
        return kBlErrorBadHandle;
    BlStaticBuffer_ReleaseAll(&logger->buffer);
    BlStaticBuffer_Free(&logger->buffer);
    if (logger->json != nullptr)
        delete logger->json;
    if (logger->excluded != nullptr)
        delete logger->excluded;
    if (logger != nullptr)
        free(logger);
    return kBlErrorSuccess;
}

// 0010188c
blErrorCode BlAppLogger_Configure(void* handle, const char* text)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr && text == nullptr)
        return kBlErrorBadHandle;
    JSONNODE* root = json_parse(text);
    // checks the text, not the parse.
    if (text == nullptr)
        return kBlErrorBadData;
    blErrorCode error = L_ProcessLogConfigJSON(logger, root);
    if (error != kBlErrorSuccess) {
        json_delete(root);
        return error;
    }
    json_delete(root);
    L_SerializeInLogProcessingQueue(logger);
    logger->configured = 1;
    return kBlErrorSuccess;
}

// 00101904
blErrorCode BlAppLogger_Log(void* handle, u32 type, u32 level, u32 category, const char* message, const u8* data,
                            u32 dataSize)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr)
        return kBlErrorBadHandle;
    if (logger->configured == 0)
        return kBlErrorBadOperation;
    if (logger->excluded->ItemExists(category) && *logger->excluded->GetItem(category) != 0)
        return kBlErrorSuccess;
    SAppLog log;
    char uuid[0x28];
    BlMemZero(&log, sizeof(log));
    BlGenUUID(uuid, sizeof(uuid));
    log.identifier = BlHash(uuid);
    log.type = type;
    log.category = category;
    log.seconds = BlSecondsSince1970(0);
    log.date = BlDate_FromSecondsSinceReferenceDate(log.seconds);
    log.level = level;
    if (message != nullptr)
        BlStrCpy(log.message, message, sizeof(log.message));
    if (data != nullptr) {
        // the alloc is not checked.
        u8* copy = BlStaticBuffer_AllocInt(&logger->buffer, dataSize, __FILE__, __LINE__);
        BlMemCpy(copy, data, dataSize);
        log.dataSize = dataSize;
        log.data = copy;
    }
    // capacity is the free slots, so only half the queue is used.
    if (logger->pending.GetNumItems() >= logger->pending.Capacity())
        return kBlErrorOutOfSpace;
    logger->pending.Push(log);
    return kBlErrorSuccess;
}

// 00101c20: sent logs are retried every two minutes.
void BlAppLogger_Update(void* handle)
{
    SAppLogController* logger = static_cast<SAppLogController*>(handle);
    if (logger == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return;
    }
    u32 now = BlSecondsSince1970(1);
    L_ProcessLogQueue(logger, &logger->pending, &logger->sent);
    if (now - logger->lastSendTime > 0x77) {
        L_ProcessLogQueue(logger, &logger->sent, nullptr);
        logger->lastSendTime = now;
    }
}

// 00101ca8
void BlAppLogger_Shutdown(void* handle)
{
    L_SerializeOutLogProcessingQueue(handle);
}
