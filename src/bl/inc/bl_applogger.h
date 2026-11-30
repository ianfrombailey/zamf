// queued application logs sent to the console, the black box or a remote server, from bl_applogger.cpp.
#pragma once

#include "bl_date.h"

// where a log goes (a mask).
enum {
    kAppLogTypeConsole = 1,
    kAppLogTypeBlackbox = 2,
    kAppLogTypeRemote = 4,
};

// log levels (a mask).
enum {
    kAppLogLevelInformation = 1,
    kAppLogLevelWarnings = 2,
    kAppLogLevelErrors = 4,
};

struct SAppLog {
    u32 identifier; // 0x0: hash of a uuid
    blDate date; // 0x4
    f64 seconds; // 0x10: seconds since 1970
    u32 level; // 0x18
    u32 type; // 0x1c
    u32 category; // 0x20
    char message[0x400]; // 0x24
    u8* data; // 0x424
    u32 dataSize; // 0x428
};
CHECK_OFFSET(SAppLog, data, 0x424);
CHECK_SIZE(SAppLog, 0x430);

// called with (processed, log, context).
typedef void (*BlAppLogFunc)(int ok, const SAppLog* log, void* context);

void* BlAppLogger_Init(void* web, void* mutex, u32 bufferSize, BlAppLogFunc callback, void* context);
blErrorCode BlAppLogger_Free(void* logger);
blErrorCode BlAppLogger_Configure(void* logger, const char* json);
blErrorCode BlAppLogger_Log(void* logger, u32 type, u32 level, u32 category, const char* message, const u8* data,
                            u32 dataSize);
void BlAppLogger_Update(void* logger);
void BlAppLogger_Shutdown(void* logger);
