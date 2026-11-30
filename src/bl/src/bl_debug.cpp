#include "bl_debug.h"

#include "bl_func.h"

// 00107cd4: formats the error for the ack box and hands the code back, so callers can return it.
blErrorCode BlDebug_PushError(blErrorCode error, const char* file, u32 line, bool fatal)
{
    char text[256];
    BlMemZero(text, sizeof(text));
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "ERROR: %s occurred at %s:%d\n", BlGetErrorDesc(error), file,
        line);
    BlAckBox_Record(text);
    return error;
}
