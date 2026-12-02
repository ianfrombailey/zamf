#include "bl_http.h"

#include "bl_debug.h"
#include "bl_file.h"
#include "bl_func.h"
#include "bl_permdata.h"
#include "bl_socket.h"
#include "PortServer.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <strings.h>

// from bl_app.cpp (game side).
const char* BlGetAppName();
const char* BlGetAppVersion();
const char* BlGetDeviceID();
const char* BlGetDeviceLanguage();

// where the body goes.
enum {
    kHttpOutputFile = 0,
    kHttpOutputBuffer = 1,
    kHttpOutputDiscard = 2,
};

// how the request body is given.
enum {
    kHttpBodyNone = 0,
    kHttpBodyData = 1,
    kHttpBodyCallback = 2,
};

// the request progress.
enum {
    kHttpStateConnecting = 1,
    kHttpStateSending = 2,
    kHttpStateWaiting = 5,
    kHttpStateStatusLine = 6,
    kHttpStateHeaders = 7,
    kHttpStateBody = 8,
};

struct SHttpRequest {
    int state; // 0x0
    void* sslSocket; // 0x4
    void* socket; // 0x8
    void* activeSocket; // 0xc
    BlHttpRequestMethod method; // 0x10
    char resource[0x800]; // 0x14
    char host[0x204]; // 0x814
    u32 lineLength; // 0xa18
    char line[0x800]; // 0xa1c
    u32 recvBufferSize; // 0x121c
    u8* recvBuffer; // 0x1220
    u8* readPtr; // 0x1224
    u32 readSize; // 0x1228
    u32 readPos; // 0x122c
    int sawCR; // 0x1230
    int outputMode; // 0x1234
    blHttpResponseInfo* response; // 0x1238
    int redirectPending; // 0x123c
    int bodyType; // 0x1240
    u8* bodyData; // 0x1244
    BlHttpBodyFunc bodyCallback; // 0x1248
    void* bodyContext; // 0x124c
    u32 bodySize; // 0x1250
    void* output; // 0x1254: a file handle or a buffer
    u8* outputCursor; // 0x1258
    u32 outputCapacity; // 0x125c
    u32 outputUsed; // 0x1260
    u32 rangeStart; // 0x1264
    int timeout; // 0x1268
    const SHeader* extraHeaders; // 0x126c
    u32 extraHeaderCount; // 0x1270
    void* readBytesContext; // 0x1274
    BlHttpReadBytesFunc readBytesCallback; // 0x1278
    int notChunked; // 0x127c
    u32 startTime; // 0x1280
    BlHttpReallocFunc reallocCallback; // 0x1284
    void* reallocContext; // 0x1288
};
CHECK_OFFSET(SHttpRequest, host, 0x814);
CHECK_OFFSET(SHttpRequest, recvBufferSize, 0x121c);
CHECK_OFFSET(SHttpRequest, response, 0x1238);
CHECK_OFFSET(SHttpRequest, reallocContext, 0x1288);
CHECK_SIZE(SHttpRequest, 0x128c);

// 0038aaf4: indexed by BlHttpRequestMethod
static const char* kMethodString[] = {"GET ", "POST ", "DELETE ", "PUT "};

// 00115198: both sockets are made up front. the active one is chosen and then cleared, as in the original.
void* BlHttpRequest_Create(u32 bufferSize, int https, FILE* log)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(malloc(sizeof(SHttpRequest)));
    request->sslSocket = BlSocket_CreateSSL();
    request->socket = BlSocket_Create();
    if (https == 0)
        request->activeSocket = request->socket;
    else
        request->activeSocket = request->sslSocket;
    request->activeSocket = nullptr;
    request->sawCR = 0;
    request->recvBufferSize = bufferSize;
    request->recvBuffer = static_cast<u8*>(malloc(bufferSize));
    request->bodyType = kHttpBodyNone;
    request->bodyData = nullptr;
    request->bodyCallback = nullptr;
    request->bodyContext = nullptr;
    request->bodySize = 0;
    request->extraHeaders = nullptr;
    request->extraHeaderCount = 0;
    request->timeout = -1;
    request->readBytesCallback = nullptr;
    request->readBytesContext = nullptr;
    return request;
}

// 00115294
blErrorCode BlHttpRequest_Destroy(void* handle)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (request->recvBuffer != nullptr)
        free(request->recvBuffer);
    BlSocket_Destroy(request->sslSocket);
    BlSocket_Destroy(request->socket);
    request->socket = nullptr;
    request->sslSocket = request->socket;
    request->activeSocket = request->sslSocket;
    request->state = 0;
    if (request != nullptr)
        free(request);
    return kBlErrorSuccess;
}

// 0011531c
blErrorCode BlHttpRequest_SetMethod(void* handle, BlHttpRequestMethod method)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    request->method = method;
    return kBlErrorSuccess;
}

// 00115354
blErrorCode BlHttpRequest_SetResource(void* handle, const char* resource)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    BlStrCpy(request->resource, resource, sizeof(request->resource));
    return kBlErrorSuccess;
}

// 001153a4
blErrorCode BlHttpRequest_SetUseHttps(void* handle, int https)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (https == 0)
        request->activeSocket = request->socket;
    else
        request->activeSocket = request->sslSocket;
    return kBlErrorSuccess;
}

// 001153f0
blErrorCode BlHttpRequest_SetHost(void* handle, const char* host)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    BlStrCpy(request->host, host, sizeof(request->host));
    return kBlErrorSuccess;
}

// 0011544c
static void L_ClearLine(SHttpRequest* request)
{
    request->lineLength = 0;
    request->line[0] = '\0';
}

// 0011546c: gathers received bytes into line until a CRLF, true when a line is complete. a lone CR is kept in the
// line, but the original also skips the byte after it.
static int L_ReadLine(SHttpRequest* request)
{
    while (request->readPos < request->readSize) {
        if (*request->readPtr == '\n' && request->sawCR != 0) {
            request->line[request->lineLength] = '\0';
            request->lineLength++;
            request->readPos++;
            request->readPtr++;
            request->sawCR = 0;
            return 1;
        }
        if (*request->readPtr == '\r') {
            if (request->sawCR != 0) {
                request->line[request->lineLength] = '\r';
                request->lineLength++;
                request->readPos++;
                request->readPtr++;
            }
            request->sawCR = 1;
            request->readPos++;
            request->readPtr++;
        } else {
            if (request->sawCR != 0) {
                request->line[request->lineLength] = '\r';
                request->lineLength++;
                request->readPos++;
                request->readPtr++;
            }
            request->sawCR = 0;
            request->line[request->lineLength] = static_cast<char>(*request->readPtr);
            request->lineLength++;
            request->readPos++;
            request->readPtr++;
        }
    }
    return 0;
}

// moves the header pointers after the output buffer moved.
static void L_RebaseHeaders(blHttpResponseInfo* info, u8* oldBase, u8* newBase)
{
    for (u32 i = 0; i < info->headerCount; i++) {
        ptrdiff_t nameOffset = reinterpret_cast<const u8*>(info->headers[i].name) - oldBase;
        ptrdiff_t valueOffset = reinterpret_cast<const u8*>(info->headers[i].value) - oldBase;
        info->headers[i].name = reinterpret_cast<const char*>(newBase + nameOffset);
        info->headers[i].value = reinterpret_cast<const char*>(newBase + valueOffset);
    }
}

// 00115610: copies a header into the output buffer, growing it through the callback when one is set.
static void L_AddHeader(SHttpRequest* request, const char* name, const char* value)
{
    if (request->outputMode != kHttpOutputBuffer)
        return;
    blHttpResponseInfo* info = request->response;
    SHeader* header = &info->headers[info->headerCount];
    u8* output = static_cast<u8*>(request->output);
    char* dst = reinterpret_cast<char*>(output + request->outputUsed);
    header->name = dst;
    if (request->reallocCallback != nullptr) {
        u32 needed = BlStrnLen(name, 0x4000) + BlStrnLen(value, 0x4000) + 2;
        while (request->outputCapacity < request->outputUsed + needed) {
            u32 newSize = 0;
            u8* grown = request->reallocCallback(static_cast<u8*>(request->output), request->outputCapacity, &newSize,
                                                 request->reallocContext);
            if (grown != nullptr) {
                L_RebaseHeaders(request->response, static_cast<u8*>(request->output), grown);
                request->outputCapacity = newSize;
                request->output = grown;
                dst = reinterpret_cast<char*>(grown + request->outputUsed);
                header->name = dst;
            }
        }
    }
    u32 length = BlStrCpy(dst, name, request->outputCapacity - request->outputUsed);
    request->outputUsed += length + 1;
    dst = reinterpret_cast<char*>(static_cast<u8*>(request->output) + request->outputUsed);
    header->value = dst;
    length = BlStrCpy(dst, value, request->outputCapacity - request->outputUsed);
    request->outputUsed += length + 1;
    request->response->headerCount++;
}

// 00115858: one "name: value" header line. a redirect's Location becomes the next target.
static void L_ParseHeaderLine(SHttpRequest* request)
{
    char* name = strtok(request->line, ":");
    if (name == nullptr)
        return;
    char* value = name + BlStrLen(name) + 1;
    if (value != nullptr && *value == ' ')
        value++;
    L_AddHeader(request, name, value);
    if (request->response->status == 302 || request->response->status == 301) {
        if (strcasecmp(name, "Location") == 0) {
            char* slash = strchr(value, '/');
            char* colon = strchr(value, ':');
            if (slash == nullptr || colon == nullptr || slash <= colon) {
                if (value != nullptr) {
                    if (*value == '/')
                        BlHttpRequest_SetResource(request, "");
                    else
                        BlHttpRequest_SetResource(request, "/");
                    BlStrCat(request->resource, value, sizeof(request->resource));
                }
            } else {
                BlHttpRequest_SetURL(request, value);
            }
            request->redirectPending = 0;
        }
    } else if (strcasecmp(name, "Location") == 0) {
        // the original compares with "Location" here too, so this only runs for a Location header
        if (value != nullptr && strcasecmp(value, "chunked") != 0)
            request->notChunked = 1;
        request->redirectPending = 0;
    }
}

// 001159dc: "HTTP/1.x status reason"
static void L_ParseStatusLine(SHttpRequest* request)
{
    strtok(request->line, " ");
    char* status = strtok(nullptr, " ");
    if (status == nullptr) {
        request->response->status = 0;
        return;
    }
    request->response->status = atoi(status);
    if (request->response->status == 302 || request->response->status == 301)
        request->redirectPending = 1;
    if (request->outputMode == kHttpOutputFile &&
        (static_cast<u32>(request->response->status) < 200 || 299 < static_cast<u32>(request->response->status)))
        request->outputMode = kHttpOutputDiscard;
}

// 00115aa8: takes each received block: status line, headers, then the body to the file or buffer.
static int L_OnRead(u32 size, const SSocketReader* reader)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(reader->context);
    request->readSize = size;
    request->readPos = 0;
    request->readPtr = reader->buffer;
    if (request->state == kHttpStateWaiting)
        request->state = kHttpStateStatusLine;
    if (request->state == kHttpStateStatusLine) {
        if (L_ReadLine(request) == 0)
            return 1;
        L_ParseStatusLine(request);
        L_ClearLine(request);
        request->state = kHttpStateHeaders;
    }
    if (request->state == kHttpStateHeaders) {
        while (request->readPos < request->readSize) {
            if (L_ReadLine(request) == 0)
                return 1;
            if (request->line[0] == '\0') {
                request->state = kHttpStateBody;
                break;
            }
            L_ParseHeaderLine(request);
            request->response->body = static_cast<u8*>(request->output) + request->outputUsed;
            L_ClearLine(request);
        }
    }
    if (request->state != kHttpStateBody)
        return 1;
    if (request->response != nullptr && request->readSize != request->readPos)
        BlHash(request->readPtr, request->readSize - request->readPos, &request->response->hash);
    if (request->outputMode == kHttpOutputFile) {
        if (request->readSize != request->readPos)
            BlFile_Write(request->output, request->readPtr, request->readSize - request->readPos);
        if (request->readBytesCallback != nullptr)
            request->readBytesCallback(request->readSize - request->readPos, request->readBytesContext);
    } else if (request->outputMode == kHttpOutputDiscard) {
        if (request->readSize != request->readPos) {
            u32 count = request->readSize - request->readPos;
            if (request->readBytesCallback != nullptr)
                request->readBytesCallback(count, request->readBytesContext);
            request->outputUsed += count;
        }
    } else {
        request->outputCursor = static_cast<u8*>(request->output) + request->outputUsed;
        if (request->readSize != request->readPos) {
            u32 count = request->readSize - request->readPos;
            if (request->outputCapacity < request->outputUsed + count) {
                if (request->reallocCallback == nullptr) {
                    count = request->outputCapacity - request->outputUsed;
                    request->response->status = 5001;
                } else {
                    while (request->outputCapacity < request->outputUsed + count) {
                        u32 newSize = 0;
                        u8* grown = request->reallocCallback(static_cast<u8*>(request->output),
                                                             request->outputCapacity, &newSize,
                                                             request->reallocContext);
                        if (grown == nullptr) {
                            // the loop condition is unchanged, so this repeats until a grow succeeds
                            count = request->outputCapacity - request->outputUsed;
                            request->response->status = 5001;
                        } else {
                            u8* old = static_cast<u8*>(request->output);
                            L_RebaseHeaders(request->response, old, grown);
                            request->response->body = grown + (request->response->body - old);
                            request->outputCapacity = newSize;
                            request->output = grown;
                        }
                    }
                }
            }
            if (request->output != nullptr)
                BlMemCpy(static_cast<u8*>(request->output) + request->outputUsed, request->readPtr, count);
            if (request->readBytesCallback != nullptr)
                request->readBytesCallback(count, request->readBytesContext);
            request->outputUsed += count;
        }
    }
    return 1;
}

// 00115f08: the reader's second callback, empty.
static void L_OnReadDone(void* context)
{
}

// 00115f10: sends "name: value\r\n"; an empty value sends nothing and fails.
static blErrorCode L_SendHeader(SHttpRequest* request, const char* name, const char* value)
{
    blErrorCode result = kBlErrorSuccess;
    if (name != nullptr && value != nullptr) {
        if (*value == '\0') {
            result = kBlErrorBadOperation;
        } else {
            BlSocket_Send(request->activeSocket, BlStrnLen(name, 0x100), reinterpret_cast<const u8*>(name), nullptr,
                          request->timeout);
            BlSocket_Send(request->activeSocket, 2, reinterpret_cast<const u8*>(": "), nullptr, request->timeout);
            BlSocket_Send(request->activeSocket, BlStrnLen(value, 0x800), reinterpret_cast<const u8*>(value), nullptr,
                          request->timeout);
            result =
                BlSocket_Send(request->activeSocket, 2, reinterpret_cast<const u8*>("\r\n"), nullptr, request->timeout);
        }
    }
    return result;
}

// 00115fe0: the result is not returned.
static void L_SendHeader(SHttpRequest* request, const char* name, int value)
{
    char text[32];
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%i", value);
    BlSocket_Send(request->activeSocket, BlStrnLen(name, 0x100), reinterpret_cast<const u8*>(name), nullptr,
                  request->timeout);
    BlSocket_Send(request->activeSocket, 2, reinterpret_cast<const u8*>(": "), nullptr, request->timeout);
    BlSocket_Send(request->activeSocket, BlStrnLen(text, 0x800), reinterpret_cast<const u8*>(text), nullptr,
                  request->timeout);
    BlSocket_Send(request->activeSocket, 2, reinterpret_cast<const u8*>("\r\n"), nullptr, request->timeout);
}

// 001160e0
static int L_TargetIsValid(SHttpRequest* request)
{
    if (BlStrnLen(request->host, 0x800) == 0)
        return 0;
    if (BlStrnLen(request->resource, 0x800) == 0)
        return 0;
    return 1;
}

// 00116138: empty.
[[maybe_unused]] static void L_Unused(void* request)
{
}

// port: blammo's servers are gone, so the port answers in process (src/Port/Server). the reply goes through
// L_OnRead like socket data.
static blErrorCode L_PortExecute(SHttpRequest* request, SSocketReader* reader)
{
    std::string body;
    if (request->bodyType == kHttpBodyData && request->bodyData != nullptr) {
        body.assign(reinterpret_cast<const char*>(request->bodyData), request->bodySize);
    } else if (request->bodyType == kHttpBodyCallback && request->bodyCallback != nullptr) {
        u8 chunk[0x4000];
        while (body.size() < request->bodySize) {
            u32 count = request->bodyCallback(sizeof(chunk), chunk, request->bodyContext);
            if (count == 0)
                break;
            body.append(reinterpret_cast<const char*>(chunk), count);
        }
    }
    std::string reply;
    port::server::Request(request->host, request->method, request->resource, body, request->rangeStart, reply);
    request->response->headerCount = 0;
    request->state = kHttpStateWaiting;
    L_ClearLine(request);
    size_t sent = 0;
    while (sent < reply.size()) {
        u32 count = static_cast<u32>(std::min<size_t>(reply.size() - sent, request->recvBufferSize));
        BlMemCpy(request->recvBuffer, reply.data() + sent, count);
        L_OnRead(count, reader);
        sent += count;
    }
    return kBlErrorSuccess;
}

// 00116140: sends the request and reads the reply, again for each redirect.
static blErrorCode L_Execute(SHttpRequest* request)
{
    SSocketReader reader;
    reader.onRead = L_OnRead;
    reader.onDone = L_OnReadDone;
    reader.buffer = request->recvBuffer;
    reader.size = request->recvBufferSize;
    reader.context = request;
    char region[128];
    char model[128];
    char userAgent[256];
    u8 body[0x4000];
    bool again = true;
    if (request->response != nullptr)
        request->response->hash = 5381;
    blErrorCode result = kBlErrorSuccess;
    do {
        again = again || request->response->status == 302 || request->response->status == 301;
        if (!again)
            return result;
        again = false;
        if (L_TargetIsValid(request) == 0)
            return kBlErrorNetworkMalformedURL;
        return L_PortExecute(request, &reader);
        request->redirectPending = 0;
        request->notChunked = 0;
        request->response->headerCount = 0;
        request->state = kHttpStateConnecting;
        blErrorCode error = BlSocket_BlockingConnect(request->activeSocket, request->host, 80, request->timeout);
        if (error != kBlErrorSuccess) {
            BlSocket_Close(request->activeSocket);
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        }
        L_ClearLine(request);
        request->state = kHttpStateSending;
        const char* method = kMethodString[request->method];
        BlSocket_Send(request->activeSocket, static_cast<u32>(strlen(method)), reinterpret_cast<const u8*>(method),
                      nullptr, request->timeout);
        BlSocket_Send(request->activeSocket, BlStrnLen(request->resource, 0x800),
                      reinterpret_cast<const u8*>(request->resource), nullptr, request->timeout);
        BlSocket_Send(request->activeSocket, 11, reinterpret_cast<const u8*>(" HTTP/1.0\r\n"), nullptr,
                      request->timeout);
        L_SendHeader(request, "Host", request->host);
        L_SendHeader(request, "Connection", "close");
        if (request->bodyType == kHttpBodyData || request->bodyType == kHttpBodyCallback)
            L_SendHeader(request, "Content-Length", static_cast<int>(request->bodySize));
        if (request->rangeStart != 0) {
            BlStrPrintf(__FILE__, __LINE__, reinterpret_cast<char*>(body), 0x80, "bytes=%u-", request->rangeStart);
            L_SendHeader(request, "Range", reinterpret_cast<const char*>(body));
        }
        BlMemZero(region, sizeof(region));
        BlGetCountryCode(region, sizeof(region));
        L_SendHeader(request, "X-BlammoApp-Name", BlGetAppName());
        L_SendHeader(request, "X-BlammoApp-Version", BlGetAppVersion());
        L_SendHeader(request, "X-BlammoApp-DeviceID", BlGetDeviceID());
        L_SendHeader(request, "X-BlammoApp-BuildType", BlGetBuildType());
        L_SendHeader(request, "X-BlammoApp-OS", BlGetOSName());
        L_SendHeader(request, "X-BlammoApp-Region", region);
        L_SendHeader(request, "X-BlammoApp-Language", BlGetDeviceLanguage());
        L_SendHeader(request, "X-BlammoApp-Android-Subtype", BlGetCurrentMarketType());
        if (BlPermData_VarExists(BlHash("ab_group")))
            L_SendHeader(request, "X-BlammoApp-Grp", static_cast<int>(BlPermData_GetUInt(BlHash("ab_group"))));
        BlGetModelName(model);
        L_SendHeader(request, "X-BlammoApp-Model", model);
        BlStrPrintf(__FILE__, __LINE__, userAgent, sizeof(userAgent), "BlammoHttp - %s - v%s", BlGetAppName(),
                    BlGetAppVersion());
        result = L_SendHeader(request, "User-Agent", userAgent);
        for (u32 i = 0; i < request->extraHeaderCount && result == kBlErrorSuccess; i++) {
            const SHeader& header = request->extraHeaders[i];
            if (header.value != nullptr && *header.value != '\0')
                result = L_SendHeader(request, header.name, header.value);
        }
        if (result != kBlErrorSuccess) {
            BlSocket_Close(request->activeSocket);
            return result;
        }
        request->state = kHttpStateWaiting;
        if (request->bodyType == kHttpBodyData) {
            if (request->bodyData != nullptr) {
                result = BlSocket_Send(request->activeSocket, 2, reinterpret_cast<const u8*>("\r\n"), nullptr,
                                       request->timeout);
                if (result != kBlErrorSuccess) {
                    BlSocket_Close(request->activeSocket);
                    return result;
                }
                result = BlSocket_Send(request->activeSocket, request->bodySize, request->bodyData, &reader,
                                       request->timeout);
                if (result != kBlErrorSuccess) {
                    BlSocket_Close(request->activeSocket);
                    return result;
                }
            }
        } else if (request->bodyType == kHttpBodyCallback) {
            if (request->bodyCallback != nullptr) {
                result = BlSocket_Send(request->activeSocket, 2, reinterpret_cast<const u8*>("\r\n"), nullptr,
                                       request->timeout);
                u32 count = request->bodyCallback(sizeof(body), body, request->bodyContext);
                u32 sent = 0;
                while (count != 0) {
                    if (request->bodySize <= sent + count) {
                        result = BlSocket_Send(request->activeSocket, count, body, &reader, request->timeout);
                        break;
                    }
                    result = BlSocket_Send(request->activeSocket, count, body, nullptr, request->timeout);
                    if (result != kBlErrorSuccess)
                        break;
                    sent += count;
                    count = request->bodyCallback(sizeof(body), body, request->bodyContext);
                }
                if (result != kBlErrorSuccess) {
                    BlSocket_Close(request->activeSocket);
                    return result;
                }
            }
        } else {
            result = BlSocket_Send(request->activeSocket, 2, reinterpret_cast<const u8*>("\r\n"), &reader,
                                   request->timeout);
            if (result != kBlErrorSuccess) {
                BlSocket_Close(request->activeSocket);
                return result;
            }
        }
        BlSocket_Close(request->activeSocket);
    } while ((request->response->status != 302 && request->response->status != 301) ||
             request->redirectPending == 0);
    // a redirect with no Location
    return kBlErrorNetworkMalformedURL;
}

// 001168a0: the start time is not set here, so seconds uses the last buffered request's.
blErrorCode BlHttpRequest_ExecuteWithFileOutput(void* handle, blHttpResponseInfo* info, void* file, u32 offset)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    request->output = file;
    request->outputMode = kHttpOutputFile;
    request->response = info;
    request->rangeStart = offset;
    blErrorCode result = L_Execute(request);
    info->seconds = static_cast<f32>(BlGetTimeInMs(1) - request->startTime) / 1000.0f;
    return result;
}

// 00116970
blErrorCode BlHttpRequest_Execute(void* request, blHttpResponseInfo* info, u8* buffer, u32 size)
{
    return BlHttpRequest_Execute(request, info, buffer, size, nullptr, nullptr);
}

// 00116998
blErrorCode BlHttpRequest_Execute(void* handle, blHttpResponseInfo* info, u8* buffer, u32 size,
                                  BlHttpReallocFunc realloc, void* context)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    request->startTime = BlGetTimeInMs(1);
    request->output = buffer;
    request->outputCursor = buffer;
    request->outputCapacity = size;
    request->rangeStart = 0;
    request->reallocCallback = realloc;
    request->reallocContext = context;
    BlMemZero(request->output, request->outputCapacity);
    request->outputMode = kHttpOutputBuffer;
    request->response = info;
    request->outputUsed = 0;
    blErrorCode result = L_Execute(request);
    info->seconds = static_cast<f32>(BlGetTimeInMs(1) - request->startTime) / 1000.0f;
    return result;
}

// 00116aa0
blErrorCode BlHttpRequest_SetTimeout(void* handle, int timeout)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    request->timeout = timeout;
    return kBlErrorSuccess;
}

// 00116ae4
blErrorCode BlHttpRequest_SetURL(void* handle, const char* url)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    int https;
    if (BlHttpRequest_ParseURL(url, request->host, request->resource, 0x800, &https) == 0)
        return kBlErrorBadOperation;
    if (https == 0)
        request->activeSocket = request->socket;
    else
        request->activeSocket = request->sslSocket;
    return kBlErrorSuccess;
}

// 00116b64: splits a url into host and resource; https is left unset when there is no scheme. the host is cut at
// size although its buffer is smaller.
int BlHttpRequest_ParseURL(const char* url, char* host, char* resource, u32 size, int* https)
{
    const char* p;
    if (strncmp(url, "http://", 7) == 0) {
        p = url + 7;
        if (https != nullptr)
            *https = 0;
    } else {
        p = url;
        if (strncmp(url, "https://", 8) == 0) {
            p = url + 8;
            if (https != nullptr)
                *https = 1;
        }
    }
    u32 i = 0;
    while (*p != '\0' && *p != '/') {
        host[i] = *p;
        p++;
        i++;
        if (size <= i)
            return 0;
    }
    host[i] = '\0';
    i = 0;
    do {
        if (*p == '\0') {
            resource[i] = '\0';
            return 1;
        }
        resource[i] = *p;
        i++;
        p++;
    } while (i < size);
    return 0;
}

// 00116c64
blErrorCode BlHttpRequest_SetRequestBodyData(void* handle, u32 size, u8* data)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (data == nullptr)
        request->bodyType = kHttpBodyNone;
    else
        request->bodyType = kHttpBodyData;
    request->bodyData = data;
    request->bodyCallback = nullptr;
    request->bodyContext = nullptr;
    request->bodySize = size;
    return kBlErrorSuccess;
}

// 00116cec
blErrorCode BlHttpRequest_SetRequestBodyDataCallback(void* handle, BlHttpBodyFunc callback, void* context,
                                                     u32 size)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    request->bodyType = kHttpBodyCallback;
    request->bodyData = nullptr;
    request->bodyContext = context;
    request->bodyCallback = callback;
    request->bodySize = size;
    return kBlErrorSuccess;
}

// 00116d64
blErrorCode BlHttpRequest_SetExtraRequestHeaders(void* handle, const SHeader* headers, u32 count)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    request->extraHeaders = headers;
    request->extraHeaderCount = count;
    return kBlErrorSuccess;
}

// 00116db8
const char* BlHttpRequest_GetHeaderVal(blHttpResponseInfo& info, const char* name)
{
    for (u32 i = 0; i < info.headerCount; i++) {
        if (strcasecmp(name, info.headers[i].name) == 0)
            return info.headers[i].value;
    }
    return nullptr;
}

// 00116e14
blErrorCode BlHttpRequest_SetReadBytesCallback(void* handle, BlHttpReadBytesFunc callback, void* context)
{
    SHttpRequest* request = static_cast<SHttpRequest*>(handle);
    if (request == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    request->readBytesCallback = callback;
    request->readBytesContext = context;
    return kBlErrorSuccess;
}

// 00116e68: abs, an out of line inline.
[[maybe_unused]] static int L_Abs(int value)
{
    return value < 0 ? -value : value;
}
