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

// pixel formats, in the order of the name and bits-per-pixel tables.
enum blPixelFormat {
    kBlPixelFormatA8 = 0,
    kBlPixelFormatRGB888 = 1,
    kBlPixelFormatRGBA8888 = 2,
    kBlPixelFormatRGB565 = 3,
    kBlPixelFormatRGBA5551 = 4,
    kBlPixelFormatRGBA4444 = 5,
    kBlPixelFormatUnknown = 7,
};

struct blVec2 {
    f32 x;
    f32 y;
};

struct blRect {
    blVec2 min;
    blVec2 max;
};

// the nine anchor points of a rect, in the order of the anchor name table. only the names are in the binary.
enum blAnchor {
    kBlAnchorTopLeft = 0,
    kBlAnchorTop = 1,
    kBlAnchorTopRight = 2,
    kBlAnchorLeft = 3,
    kBlAnchorCenter = 4,
    kBlAnchorRight = 5,
    kBlAnchorBottomLeft = 6,
    kBlAnchorBottom = 7,
    kBlAnchorBottomRight = 8,
};

// 000d3470
inline int BlStrCmp(const char* a, const char* b)
{
    return strcmp(a, b);
}

// 000bd6ac
inline f32 BlMin(f32 a, f32 b)
{
    return a < b ? a : b;
}

// 00102dc0
inline u32 BlMin(u32 a, u32 b)
{
    return a < b ? a : b;
}

// 000fdfd4
inline int BlMin(int a, int b)
{
    return a < b ? a : b;
}

// 000cb544
inline u32 BlMax(u32 a, u32 b)
{
    return a > b ? a : b;
}

// 000fdff0
inline int BlMax(int a, int b)
{
    return a > b ? a : b;
}

// 0010aa30: djb2 over data.
inline u32 BlHash(const u8* data, u32 size)
{
    u32 hash = 5381;
    for (u32 i = 0; i < size; i++)
        hash = hash * 33 + data[i];
    return hash;
}

// 0010a9ec: continues a djb2 hash.
inline void BlHash(const u8* data, u32 size, u32* hash)
{
    for (u32 i = 0; i < size; i++)
        *hash = *hash * 32 + *hash + data[i];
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

// 000c7660
inline void* BlMemCpy(void* dst, const void* src, u32 size)
{
    return memcpy(dst, src, size);
}

// 000c7684
inline u32 BlStrLen(const char* text)
{
    return static_cast<u32>(strlen(text));
}

// 000c769c
inline u32 BlStrCat(char* dst, const char* src, u32 size)
{
    return static_cast<u32>(strlcat(dst, src, size));
}

// 00102e0c
inline void* BlMemMove(void* dst, const void* src, u32 size)
{
    return memmove(dst, src, size);
}

// 000bd7cc
inline blVec2 operator-(const blVec2& a, const blVec2& b)
{
    blVec2 result;
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    return result;
}

// 000e5c30
inline blVec2 operator+(const blVec2& a, const blVec2& b)
{
    blVec2 result;
    result.x = a.x + b.x;
    result.y = a.y + b.y;
    return result;
}

// 000e5cb4
inline blVec2 operator*(const blVec2& a, f32 b)
{
    blVec2 result;
    result.x = a.x * b;
    result.y = a.y * b;
    return result;
}

// 0010d1dc
inline blVec2 BlRectDims(const blRect& rect)
{
    return rect.max - rect.min;
}

// 000f5de8
inline blVec2 BlRect_GetCenter(const blRect& rect)
{
    return rect.min + (rect.max - rect.min) * 0.5f;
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

// 000c770c
inline u32 BlColour_GetA(u32 colour)
{
    return colour >> 24;
}

// run2 additions

// 000d84b4: the size is not used.
inline u32 BlStrnLen(const char* text, u32 size)
{
    return static_cast<u32>(strlen(text));
}

// end run2 additions
