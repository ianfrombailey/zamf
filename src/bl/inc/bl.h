// blammo engine base: types and the small inline helpers every file uses (the library has out of line copies of
// them in the first object, bl_app.cpp).
#pragma once

#include <cstdlib>

#include "Decomp.h"

#include <cmath>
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

struct blVec3 {
    f32 x;
    f32 y;
    f32 z;
};

struct blVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

// column major matrices as gl takes them.
struct blMat2x2 {
    f32 m[4];
};

struct blMat3x3 {
    f32 m[9];
};

// a 3d affine transform: three columns of rotation and scale, then the translation.
struct blMat3x4 {
    f32 m[12];
};

struct blUIntPoint2 {
    u32 x;
    u32 y;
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

// the sprite functions name the same nine anchors bl2DAnchor.
typedef blAnchor bl2DAnchor;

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
// 000dcc10
inline int BlStrnCmp(const char* a, const char* b, u32 count)
{
    return strncmp(a, b, count);
}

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

// 0010d170 (emitted in bl_fontrenderer.cpp)
inline blVec2& operator+=(blVec2& a, const blVec2& b)
{
    a = a + b;
    return a;
}

// 000e5cb4
inline blVec2 operator*(const blVec2& a, f32 b)
{
    blVec2 result;
    result.x = a.x * b;
    result.y = a.y * b;
    return result;
}

// 000c06ac: clears the sign bit.
inline f32 BlAbs(f32 value)
{
    return value < 0.0f ? -value : value;
}

// 000e5b98
inline int BlAbs(int value)
{
    return value < 0 ? -value : value;
}

// a 2d affine transform, column major: x' = a x + c y + tx, y' = b x + d y + ty.
struct blMat2x3 {
    f32 a;  // 0x00
    f32 b;  // 0x04
    f32 c;  // 0x08
    f32 d;  // 0x0c
    f32 tx; // 0x10
    f32 ty; // 0x14
};

// 000e5d14: m applied after n.
inline blMat2x3 operator*(const blMat2x3& m, const blMat2x3& n)
{
    blMat2x3 result;
    result.a = m.a * n.a + m.c * n.b;
    result.b = m.b * n.a + m.d * n.b;
    result.c = m.a * n.c + m.c * n.d;
    result.d = m.b * n.c + m.d * n.d;
    result.tx = m.a * n.tx + m.c * n.ty + m.tx;
    result.ty = m.b * n.tx + m.d * n.ty + m.ty;
    return result;
}

// 000e5e8c
inline blVec2 operator*(const blMat2x3& m, const blVec2& v)
{
    blVec2 result;
    result.x = m.a * v.x + m.c * v.y + m.tx;
    result.y = m.b * v.x + m.d * v.y + m.ty;
    return result;
}

// 0010d23c: both corners (the result is not normalised).
inline blRect operator*(const blMat2x3& m, const blRect& r)
{
    blRect result;
    result.min = m * r.min;
    result.max = m * r.max;
    return result;
}

// 000fe00c
inline int BlClamp(int value, int low, int high)
{
    return BlMin(BlMax(value, low), high);
}

// 00143eb4
inline u32 BlClamp(u32 value, u32 low, u32 high)
{
    return BlMin(BlMax(value, low), high);
}

// 000fe038
inline void BlQSort(void* base, u32 count, u32 size, int (*compare)(const void*, const void*))
{
    qsort(base, count, size, compare);
}

// 000c06bc: equal within 0.0001 on each axis.
inline bool operator==(const blVec2& a, const blVec2& b)
{
    return BlAbs(a.x - b.x) <= 0.0001f && BlAbs(a.y - b.y) <= 0.0001f;
}

// 00195204: equal within epsilon on each axis.
inline bool BlVec2_Equ(const blVec2& a, const blVec2& b, f32 epsilon)
{
    return BlAbs(a.x - b.x) <= epsilon && BlAbs(a.y - b.y) <= epsilon;
}

// 000c073c
inline bool operator!=(const blVec2& a, const blVec2& b)
{
    return !(a == b);
}

// 0010d200
inline bool operator!=(const blRect& a, const blRect& b)
{
    return a.min != b.min || a.max != b.max;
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

// 000c3cb0
inline void BlColour_SetA(u32& colour, u32 a)
{
    colour = (colour & 0xffffff) | a << 24;
}

// 000c075c
inline f32 BlVec2_DistanceBetweenPoints(const blVec2& a, const blVec2& b)
{
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

// 000ed5d8: min and max swapped where they are the wrong way round.
inline blRect BlRect_MakeValid(const blRect& rect)
{
    blRect valid = rect;
    if (rect.min.x > rect.max.x) {
        valid.min.x = rect.max.x;
        valid.max.x = rect.min.x;
    }
    if (rect.min.y > rect.max.y) {
        valid.min.y = rect.max.y;
        valid.max.y = rect.min.y;
    }
    return valid;
}

// 000e5f2c
inline blRect BlRect_Move(const blRect& rect, const blVec2& offset)
{
    blRect moved;
    moved.min = rect.min + offset;
    moved.max = rect.max + offset;
    return moved;
}

// run2 additions

// 000d84b4: the size is not used.
inline u32 BlStrnLen(const char* text, u32 size)
{
    return static_cast<u32>(strlen(text));
}

// end run2 additions

// run3 additions

// 000c76e8
inline u32 BlColour_FromRGBA(u32 r, u32 g, u32 b, u32 a)
{
    return r | a << 24 | b << 16 | g << 8;
}

// end run3 additions

// run4 additions

// 000e5bdc
inline f32 BlMax(f32 a, f32 b)
{
    return a > b ? a : b;
}

// 00102ddc
inline f32 BlLerp(f32 a, f32 b, f32 t)
{
    return (b - a) * t + a;
}

// end run4 additions

// 000f4778
inline bool BlFloatEqu(f32 a, f32 b, f32 epsilon)
{
    return BlAbs(a - b) <= epsilon;
}

// 000e5f7c: the four transformed corners.
inline blRect blRect_CalcBoundingRect(const blRect& rect, const blMat2x3& m)
{
    const blVec2 corners[4] = {{rect.min.x, rect.min.y}, {rect.min.x, rect.max.y}, {rect.max.x, rect.min.y},
        {rect.max.x, rect.max.y}};
    blRect bounds;
    for (int i = 0; i < 4; i++) {
        blVec2 p = m * corners[i];
        if (i == 0) {
            bounds.min = p;
            bounds.max = p;
        }
        bounds.min.x = BlMin(bounds.min.x, p.x);
        bounds.max.x = BlMax(bounds.max.x, p.x);
        bounds.min.y = BlMin(bounds.min.y, p.y);
        bounds.max.y = BlMax(bounds.max.y, p.y);
    }
    return bounds;
}

// run5 additions

#include <cmath>

// 000e5bb0: through double sqrt.
inline f32 BlSqrt(f32 value)
{
    return static_cast<f32>(sqrt(static_cast<f64>(value)));
}

// 000e5c74: the dot product.
inline f32 operator*(const blVec2& a, const blVec2& b)
{
    return a.x * b.x + a.y * b.y;
}

// 00143e68
inline f32 BlSq(f32 value)
{
    return value * value;
}

// 00143ee0
inline f32 BlVec2_LengthSq(const blVec2& v)
{
    return v * v;
}

// 000e5cf0
inline f32 BlVec2_Length(const blVec2& v)
{
    return BlSqrt(v * v);
}

// 000f47ac
inline f32 BlClamp(f32 value, f32 low, f32 high)
{
    return BlMin(BlMax(value, low), high);
}

// 00120138
inline f32 BlCos(f32 radians)
{
    return cosf(radians);
}

// 00120150
inline f32 BlSin(f32 radians)
{
    return sinf(radians);
}

// 00120168
inline f32 BlDegToRads(f32 degrees)
{
    return degrees * 0.017453289f;
}

// 00120184
inline blVec2 operator/(const blVec2& v, f32 divisor)
{
    blVec2 result;
    result.x = v.x / divisor;
    result.y = v.y / divisor;
    return result;
}

// 001201c0: no zero length check.
inline blVec2 BlVec2_Unit(const blVec2& v)
{
    return v / BlVec2_Length(v);
}

// end run5 additions

// run6 additions

// 000cb560: the edges count as inside.
inline int BlRect_ContainsPoint(const blRect& rect, const blVec2& point)
{
    if (point.x >= rect.min.x && point.x <= rect.max.x && point.y >= rect.min.y && point.y <= rect.max.y)
        return 1;
    return 0;
}

// end run6 additions

// run13 additions
// 000bdd60 (bl_app.cpp)
const char* BlGetDeviceLanguage();
// end run13 additions

// run14 additions
// 001aaa5c (inline instance in episode_manager)
inline f32 BlVec2_DistanceBetweenPointsSq(const blVec2& a, const blVec2& b)
{
    f32 x = a.x - b.x;
    f32 y = a.y - b.y;
    return x * x + y * y;
}
// end run14 additions

// run15 additions
// 00155d80
inline u32 BlFloatRound(f32 value)
{
    return static_cast<u32>(value + 0.5f);
}
// 00143e80
inline u32 BlFloatFloor(f32 value)
{
    return static_cast<u32>(value);
}
// 00143e94
inline u32 BlFloatCeiling(f32 value)
{
    return static_cast<u32>(ceilf(value));
}
// end run15 additions
// run34 additions
const char* BlGetDeviceID(); // 000bdd00
// 002fa730 (the instance is in zf_eventmanager's object)
inline void BlStrReplaceChar(char* text, char from, char to)
{
    for (char* c = text; *c != '\0'; c++) {
        if (from == *c)
            *c = to;
    }
}
// end run34 additions
// run35 additions
// 002fa7a4: the android build has no push token.
inline const u8* BlPushNotifications_GetTokenData() { return nullptr; }
// end run35 additions
// run36 additions
// 0014a7a8: empty on android.
inline void BlGameCenter_ShowAchievements() {}
// 00265494: no issue reporter on android. the callback's first parameter is blIssueReporterExitCondition.
inline void BlIssueReporter_Present(void (*callback)(int, const char*, const char*, const char*, void*), void* data) {}
// end run36 additions
