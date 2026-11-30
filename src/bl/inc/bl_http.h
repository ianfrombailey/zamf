// blocking http/1.0 requests from bl_http.cpp.
#pragma once

#include "bl.h"

#include <cstdio>

enum BlHttpRequestMethod {
    kBlHttpGet = 0,
    kBlHttpPost = 1,
    kBlHttpDelete = 2,
    kBlHttpPut = 3,
};

struct SHeader {
    const char* name; // 0x0
    const char* value; // 0x4
};

struct blHttpResponseInfo {
    int status; // 0x0: 5001 when the body did not fit
    f32 seconds; // 0x4
    SHeader headers[0x80]; // 0x8: names and values point into the output buffer
    u32 headerCount; // 0x408
    u8* body; // 0x40c
    u32 hash; // 0x410: djb2 of the body
};
CHECK_OFFSET(blHttpResponseInfo, headerCount, 0x408);
CHECK_SIZE(blHttpResponseInfo, 0x414);

// grows the output buffer: (buffer, size, new size out, context), returns the new buffer or null.
typedef u8* (*BlHttpReallocFunc)(u8* buffer, u32 size, u32* newSize, void* context);
// fills the request body: (size, buffer, context), returns the bytes written.
typedef u32 (*BlHttpBodyFunc)(u32 size, u8* buffer, void* context);
typedef void (*BlHttpReadBytesFunc)(u32 size, void* context);

void* BlHttpRequest_Create(u32 bufferSize, int https, FILE* log);
blErrorCode BlHttpRequest_Destroy(void* request);
blErrorCode BlHttpRequest_SetMethod(void* request, BlHttpRequestMethod method);
blErrorCode BlHttpRequest_SetResource(void* request, const char* resource);
blErrorCode BlHttpRequest_SetUseHttps(void* request, int https);
blErrorCode BlHttpRequest_SetHost(void* request, const char* host);
blErrorCode BlHttpRequest_ExecuteWithFileOutput(void* request, blHttpResponseInfo* info, void* file, u32 offset);
blErrorCode BlHttpRequest_Execute(void* request, blHttpResponseInfo* info, u8* buffer, u32 size);
blErrorCode BlHttpRequest_Execute(void* request, blHttpResponseInfo* info, u8* buffer, u32 size,
                                  BlHttpReallocFunc realloc, void* context);
blErrorCode BlHttpRequest_SetTimeout(void* request, int timeout);
blErrorCode BlHttpRequest_SetURL(void* request, const char* url);
int BlHttpRequest_ParseURL(const char* url, char* host, char* resource, u32 size, int* https);
blErrorCode BlHttpRequest_SetRequestBodyData(void* request, u32 size, u8* data);
blErrorCode BlHttpRequest_SetRequestBodyDataCallback(void* request, BlHttpBodyFunc callback, void* context,
                                                     u32 size);
blErrorCode BlHttpRequest_SetExtraRequestHeaders(void* request, const SHeader* headers, u32 count);
const char* BlHttpRequest_GetHeaderVal(blHttpResponseInfo& info, const char* name);
blErrorCode BlHttpRequest_SetReadBytesCallback(void* request, BlHttpReadBytesFunc callback, void* context);
