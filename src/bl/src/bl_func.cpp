#include "bl_func.h"

// 003fe794
static const char* s_errorDescs[] = {
    "success",
    "unknown",
    "out of memory",
    "out of space",
    "bad operation",
    "end of file",
    "not a BL file",
    "bad data code",
    "bad version",
    "bad hash",
    "file not found",
    "bad handle",
    "bad data",
    "item not found",
    "Network Error: General",
    "Network Error: Bad Response",
    "Network Error: 404",
    "Network Error: Malformed URL",
    "Network Error: Host Not Found",
    "Network Error: Timed Out",
    "Network Error: Socket Died",
    "file is too old",
    "bad timestamp",
    "Duplicate",
    "???",
};

// 0010fc60
const char* BlGetErrorDesc(blErrorCode error)
{
    return s_errorDescs[error];
}

// 0010fc90
void BlSetMainThread()
{
    NOT_DECOMPILED(0x0010fc90);
}

// 00110f54
u32 BlGetTimeInMs(int a)
{
    NOT_DECOMPILED(0x00110f54);
}

// 00112e0c
int BlStrPrintf(const char* file, u32 line, char* dst, u32 size, const char* format, ...)
{
    NOT_DECOMPILED(0x00112e0c);
}
