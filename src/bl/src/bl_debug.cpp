#include "bl_debug.h"

#include "bl_func.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 00107cd4: formats the error for the ack box and hands the code back, so callers can return it.
blErrorCode BlDebug_PushError(blErrorCode error, const char* file, u32 line, bool fatal)
{
    char text[256];
    BlMemZero(text, sizeof(text));
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "ERROR: %s occurred at %s:%d\n", BlGetErrorDesc(error), file,
        line);
    BlAckBox_Record(text);
    // port dev aid: ZAMF_ERRORS prints every pushed error
    static const bool s_print = getenv("ZAMF_ERRORS") != nullptr;
    if (s_print)
        fputs(text, stderr);
    return error;
}

// 003ffa0c..003ffa1c: the watched memory and the function counter.
static void* s_pWatchAddress;
static void* s_pWatchDesiredValue;
static u32 s_watchSz;
static u32 s_functionNumber;
static u32 s_breakOnFunction = (u32)-1; // 003fe734
static u32 s_breakEnabled;              // 003ffa1c

// 00107bdc: remembers the value the memory should keep.
void BlDebug_Watch(void* address, const void* desired, u32 size)
{
    s_pWatchAddress = address;
    s_pWatchDesiredValue = malloc(size);
    memcpy(s_pWatchDesiredValue, desired, size);
    s_watchSz = size;
}

// 00107c38: called at every instrumented function: reports a watched value change and counts the call.
void BlDebug_FuncBody(const char* function, const char* file, u32 line)
{
    if (s_pWatchAddress != nullptr && memcmp(s_pWatchAddress, s_pWatchDesiredValue, s_watchSz) != 0)
        puts("Watch value switched");
    s_functionNumber++;
}

// 00107ca8
void BlDebug_BreakOnFunctionNumber(u32 number, bool enable)
{
    s_breakOnFunction = number;
    s_breakEnabled = enable;
}
