// blammo engine base: types and the small inline helpers every file uses (the library has out of line copies of
// them in the first object, bl_app.cpp).
#pragma once

#include "Decomp.h"

#include <cstring>

// engine error codes. the binary has only their descriptions (BlGetErrorDesc); the names follow those.
enum blErrorCode {
    kBlErrorSuccess = 0,
    kBlErrorUnknown = 1,
    kBlErrorOutOfMemory = 2,
    kBlErrorOutOfSpace = 3,
    kBlErrorBadOperation = 4,
    kBlErrorEndOfFile = 5,
    kBlErrorNotABLFile = 6,
    kBlErrorBadDataCode = 7,
    kBlErrorBadVersion = 8,
    kBlErrorBadHash = 9,
    kBlErrorFileNotFound = 10,
    kBlErrorBadHandle = 11,
    kBlErrorBadData = 12,
    kBlErrorItemNotFound = 13,
    kBlErrorNetworkGeneral = 14,
    kBlErrorNetworkBadResponse = 15,
    kBlErrorNetwork404 = 16,
    kBlErrorNetworkMalformedURL = 17,
    kBlErrorNetworkHostNotFound = 18,
    kBlErrorNetworkTimedOut = 19,
    kBlErrorNetworkSocketDied = 20,
    kBlErrorFileTooOld = 21,
    kBlErrorBadTimestamp = 22,
    kBlErrorDuplicate = 23,
    kBlErrorCount = 24,
};

struct blVec2 {
    f32 x;
    f32 y;
};

struct blRect {
    blVec2 min;
    blVec2 max;
};

// 000bd6ac
inline f32 BlMin(f32 a, f32 b)
{
    return a < b ? a : b;
}

// 000bd6dc: djb2
inline u32 BlHash(const char* text)
{
    u32 hash = 5381;
    while (*text != '\0') {
        hash = (hash << 5) + hash + static_cast<u8>(*text);
        text++;
    }
    return hash;
}

// 000bd718
inline void BlMemZero(void* data, u32 size)
{
    memset(data, 0, size);
}

// 000bd734: strlcpy. returns the length of src; file and line are only for debugging.
inline u32 L_BlStrCpy(char* dst, const char* src, u32 size, const char* file, u32 line)
{
    if (dst == nullptr)
        return 0;
    if (src == nullptr) {
        *dst = '\0';
        return 0;
    }
    if (size == 0)
        return 0;
    u32 left = size;
    const char* s = src;
    while (--left != 0) {
        *dst++ = *s;
        if (*s == '\0')
            break;
        s++;
    }
    if (left == 0) {
        *dst = '\0';
        while (*s != '\0')
            s++;
    }
    return static_cast<u32>(s - src);
}

#define BlStrCpy(dst, src, size) L_BlStrCpy(dst, src, size, __FILE__, __LINE__)

// 000bd7cc
inline blVec2 operator-(const blVec2& a, const blVec2& b)
{
    blVec2 result;
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    return result;
}

// 000bd810
inline blVec2 BlRect_GetDimensions(blRect& rect)
{
    return rect.max - rect.min;
}

// 000bd834
inline u32 BlColour_GetR(u32 colour)
{
    return colour & 0xff;
}

// 000bd844
inline u32 BlColour_GetG(u32 colour)
{
    return (colour >> 8) & 0xff;
}

// 000bd858
inline u32 BlColour_GetB(u32 colour)
{
    return (colour >> 16) & 0xff;
}
