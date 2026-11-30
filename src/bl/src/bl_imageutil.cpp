#include "bl_imageutil.h"

#include "bl_colour.h"
#include "bl_debug.h"
#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"

#include <cstdio>
#include <cstdlib>

// 00116e7c
void BlImageUtil_DebugPrint(const blUncompressedImageData* image)
{
}

// 00116e84: rgba_4444 alpha goes in the top nibble, as in the original.
void BlImageUtil_SetPixelA(u8* pixel, blPixelFormat format, u32 alpha)
{
    switch (format) {
    case kBlPixelFormatA8:
        *pixel = static_cast<u8>(alpha);
        break;
    case kBlPixelFormatRGBA8888:
        BlColour_SetA(*reinterpret_cast<u32*>(pixel), alpha);
        break;
    case kBlPixelFormatRGBA4444: {
        u16* value = reinterpret_cast<u16*>(pixel);
        *value = static_cast<u16>((*value & 0xfff) | static_cast<u16>(alpha << 12));
        break;
    }
    default:
        break;
    }
}

// 00116f00
u8* BlImageUtil_GetPixelData(blUncompressedImageData* image, u32 x, u32 y)
{
    u32 stride = BlCalcPixelRowStride(image->format, image->width);
    return image->pPixels + x * (BlCalcBitsPerPixel(image->format) >> 3) + stride * y;
}

// 00116f48
const u8* BlImageUtil_GetPixelData(const blUncompressedImageData* image, u32 x, u32 y)
{
    u32 stride = BlCalcPixelRowStride(image->format, image->width);
    return image->pPixels + x * (BlCalcBitsPerPixel(image->format) >> 3) + stride * y;
}

// 00116f90: not supported in this build.
int BlImageUtil_LoadPng(const char* path, blUncompressedImageData* image, int flags)
{
    printf("Loading png %s\n", path);
    return 0;
}

// 00116fb8: a 'BLTX' header with flag 4, then the pixels as 64 row 'BLTB' files named by their hash in directory,
// listed by hash and ended by a zero.
blErrorCode BlImageUtil_SetupExternalBlTextureData(void* buffer, u32 width, u32 height, blPixelFormat format,
    const u8* pixels, const char* directory, u32 flags)
{
    char path[516];
    u32 stride = BlCalcPixelRowStride(format, width);
    u32 header[4] = {width, height, static_cast<u32>(format), flags | 4};
    blErrorCode error = BlMutableBuffer_AppendData(buffer, reinterpret_cast<const u8*>(header), sizeof(header));
    if (error != kBlErrorSuccess)
        return error;
    for (u32 row = 0; row < height; row += 0x40) {
        u32 size = stride << 6;
        if (height < row + 0x40)
            size = stride * (height - row);
        const u8* tile = pixels + stride * row;
        u32 hash = BlHash(tile, size);
        error = BlMutableBuffer_AppendData(buffer, reinterpret_cast<const u8*>(&hash), 4);
        if (error != kBlErrorSuccess)
            return error;
        BlStrPrintf(__FILE__, __LINE__, path, sizeof(path), "%s/bltb_%08x.bltb", directory, hash);
        BlFileMgr_SaveBlFile(path, 0x42544c42, 1, tile, size, 1, 1, nullptr);
    }
    u8 end[4] = {0, 0, 0, 0};
    error = BlMutableBuffer_AppendData(buffer, end, 4);
    if (error != kBlErrorSuccess)
        return error;
    return kBlErrorSuccess;
}

// 00117170: no pixels makes a flag 2 texture (no texture of its own).
blErrorCode BlImageUtil_SetupBlTextureData(void* buffer, u32 width, u32 height, blPixelFormat format,
    const u8* pixels)
{
    u32 stride = BlCalcPixelRowStride(format, width);
    u32 header[4] = {width, height, static_cast<u32>(format), pixels == nullptr ? 2u : 0u};
    blErrorCode error = BlMutableBuffer_AppendData(buffer, reinterpret_cast<const u8*>(header), sizeof(header));
    if (error != kBlErrorSuccess)
        return error;
    if (pixels != nullptr) {
        error = BlMutableBuffer_AppendData(buffer, pixels, height * stride);
        if (error != kBlErrorSuccess)
            return error;
    }
    return kBlErrorSuccess;
}

// 00117204: rgb_565 and rgba_5551 come out as comparisons (each channel 0 or 1 with 0xff in the low byte), as in
// the original.
static void L_BlImageUtil_ConvertToRGBA8888(blUncompressedImageData* dst, const blUncompressedImageData* src)
{
    dst->format = kBlPixelFormatRGBA8888;
    dst->width = src->width;
    dst->height = src->height;
    switch (src->format) {
    case kBlPixelFormatA8:
        for (u32 y = 0; y < src->height; y++) {
            for (u32 x = 0; x < src->width; x++) {
                const u8* in = BlImageUtil_GetPixelData(src, x, y);
                *reinterpret_cast<u32*>(BlImageUtil_GetPixelData(dst, x, y)) = static_cast<u32>(*in) << 24 | 0xffffff;
            }
        }
        break;
    case kBlPixelFormatRGB888:
        for (u32 y = 0; y < src->height; y++) {
            for (u32 x = 0; x < src->width; x++) {
                const u8* in = BlImageUtil_GetPixelData(src, x, y);
                *reinterpret_cast<u32*>(BlImageUtil_GetPixelData(dst, x, y)) =
                    static_cast<u32>(in[2]) << 16 | static_cast<u32>(in[1]) << 8 | in[0] | 0xff000000;
            }
        }
        break;
    case kBlPixelFormatRGBA8888:
        BlMemCpy(dst->pPixels, src->pPixels, BlCalcPixelBufferSz(kBlPixelFormatRGBA8888, src->width, dst->height));
        break;
    case kBlPixelFormatRGB565:
        for (u32 y = 0; y < src->height; y++) {
            for (u32 x = 0; x < src->width; x++) {
                u16 v = *reinterpret_cast<const u16*>(BlImageUtil_GetPixelData(src, x, y));
                u32 r = (v & 0xf800) <= 0x1a;
                u32 g = (v & 0x7e0) <= 0x11;
                u32 b = (v & 0x1f) <= 0xa;
                *reinterpret_cast<u32*>(BlImageUtil_GetPixelData(dst, x, y)) = b | (g | r) | 0xff;
            }
        }
        break;
    case kBlPixelFormatRGBA5551:
        for (u32 y = 0; y < src->height; y++) {
            for (u32 x = 0; x < src->width; x++) {
                u16 v = *reinterpret_cast<const u16*>(BlImageUtil_GetPixelData(src, x, y));
                u32 r = (v & 0xf800) <= 0x1a;
                u32 g = (v & 0x7c0) <= 0x12;
                u32 b = (v & 0x3e) <= 0xa;
                *reinterpret_cast<u32*>(BlImageUtil_GetPixelData(dst, x, y)) = (v & 1) * 0xff | (b | (g | r));
            }
        }
        break;
    case kBlPixelFormatRGBA4444:
        for (u32 y = 0; y < src->height; y++) {
            for (u32 x = 0; x < src->width; x++) {
                u16 v = *reinterpret_cast<const u16*>(BlImageUtil_GetPixelData(src, x, y));
                u32 out = (v >> 12) << 4 | (v >> 12);
                out |= ((v & 0xf00) >> 8) << 12 | (v & 0xf00);
                out |= ((v & 0xf0) >> 4) << 20 | ((v & 0xf0) >> 4) << 16;
                out |= static_cast<u32>(v) << 28 | (v & 0xf) << 24;
                *reinterpret_cast<u32*>(BlImageUtil_GetPixelData(dst, x, y)) = out;
            }
        }
        break;
    default:
        break;
    }
}

// 00117620: only rgba_8888 (a copy) and rgba_4444 are written; other formats stay zero.
static void L_BlImageUtil_ConvertFromRGBA8888(blUncompressedImageData* dst, const blUncompressedImageData* src)
{
    dst->width = src->width;
    dst->height = src->height;
    u32 size = BlCalcPixelBufferSz(dst->format, dst->width, dst->height);
    BlMemZero(dst->pPixels, size);
    switch (dst->format) {
    case kBlPixelFormatRGBA8888:
        BlMemCpy(dst->pPixels, src->pPixels, BlCalcPixelBufferSz(kBlPixelFormatRGBA8888, src->width, src->height));
        break;
    case kBlPixelFormatRGBA4444:
        for (u32 y = 0; y < src->height; y++) {
            for (u32 x = 0; x < src->width; x++) {
                const u8* in = BlImageUtil_GetPixelData(src, x, y);
                u16* out = reinterpret_cast<u16*>(BlImageUtil_GetPixelData(dst, x, y));
                *out = static_cast<u16>((in[0] >> 4) << 12 | (in[1] >> 4) << 8 | (in[2] & 0xf0) | in[3] >> 4);
            }
        }
        break;
    default:
        break;
    }
}

// 00117770: one side must be rgba_8888.
blErrorCode BlImageUtil_Convert(blUncompressedImageData* dst, u32 dstSize, const blUncompressedImageData* src)
{
    if (src->format != kBlPixelFormatRGBA8888 && dst->format != kBlPixelFormatRGBA8888)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (dstSize < BlCalcPixelBufferSz(dst->format, src->width, src->height))
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    if (dst->format == kBlPixelFormatRGBA8888) {
        L_BlImageUtil_ConvertToRGBA8888(dst, src);
        return kBlErrorSuccess;
    }
    if (src->format == kBlPixelFormatRGBA8888) {
        L_BlImageUtil_ConvertFromRGBA8888(dst, src);
        return kBlErrorSuccess;
    }
    return BlDebug_PushError(static_cast<blErrorCode>(1), __FILE__, __LINE__, false);
}

// 0011806c: rgba_8888 rows.
void BlImageUtil_FlipVertically(blUncompressedImageData& image)
{
    u32* pixels = reinterpret_cast<u32*>(image.pPixels);
    for (u32 y = 0; y < image.height >> 1; y++) {
        for (u32 x = 0; x < image.width; x++) {
            u32 a = image.width * y + x;
            u32 b = image.width * (image.height - y - 1) + x;
            u32 t = pixels[a];
            pixels[a] = pixels[b];
            pixels[b] = t;
        }
    }
}

// 00117eac: summed channel differences of two rgba_8888 images (colour only where both pixels have alpha),
// saturating at 0xffffffff. the size term is (max - max), so 0, and both images are read up to the larger size,
// as in the original.
u32 BlImageUtil_ImageDiff(const blUncompressedImageData& a, const blUncompressedImageData& b)
{
    u32 width = BlMax(a.width, b.width);
    u32 width2 = BlMax(a.width, b.width);
    u32 height = BlMax(a.height, b.height);
    u32 height2 = BlMax(a.height, b.height);
    u32 diff = (width - width2) * (height - height2) * 0xff;
    const u32* pa = reinterpret_cast<const u32*>(a.pPixels);
    const u32* pb = reinterpret_cast<const u32*>(b.pPixels);
    for (u32 y = 0; y < height2; y++) {
        for (u32 x = 0; x < width2; x++) {
            u32 ca = pa[a.width * y + x];
            u32 cb = pb[b.width * y + x];
            u32 d = BlAbs(static_cast<int>(BlColour_GetA(ca) - BlColour_GetA(cb)));
            if (BlColour_GetA(ca) != 0 && BlColour_GetA(cb) != 0) {
                d += BlAbs(static_cast<int>(BlColour_GetR(ca) - BlColour_GetR(cb))) +
                    BlAbs(static_cast<int>(BlColour_GetG(ca) - BlColour_GetG(cb))) +
                    BlAbs(static_cast<int>(BlColour_GetB(ca) - BlColour_GetB(cb)));
            }
            if (~d <= diff)
                return 0xffffffff;
            diff += d;
        }
    }
    return diff;
}

static bool L_RowIsClear(const blUncompressedImageData* image, u32 y)
{
    for (u32 x = 0; x < image->width; x++) {
        if (image->pPixels[(image->width * y + x) * 4 + 3] != 0)
            return false;
    }
    return true;
}

static bool L_ColumnIsClear(const blUncompressedImageData* image, u32 x)
{
    for (u32 y = 0; y < image->height; y++) {
        if (image->pPixels[(image->width * y + x) * 4 + 3] != 0)
            return false;
    }
    return true;
}

// 00117bfc: a copy of an rgba_8888 image without its fully transparent border (the last row and column always
// stay). offset gets the left and bottom amounts cut.
int BlImageUtil_CreateAlphaStripped(const blUncompressedImageData* src, blUncompressedImageData* dst, blVec2* offset)
{
    u32 top = 0;
    u32 bottom = 0;
    u32 left = 0;
    u32 right = 0;
    for (u32 y = 0; y < src->height - 1 && L_RowIsClear(src, y); y++)
        top++;
    for (u32 y = src->height - 1; top < y && L_RowIsClear(src, y); y--)
        bottom++;
    for (u32 x = 0; x < src->width - 1 && L_ColumnIsClear(src, x); x++)
        left++;
    for (u32 x = src->width - 1; left < x && L_ColumnIsClear(src, x); x--)
        right++;
    dst->width = src->width - left - right;
    dst->height = src->height - top - bottom;
    dst->format = src->format;
    dst->pPixels = static_cast<u8*>(malloc(dst->width * dst->height * 4));
    u32 width = dst->width;
    for (u32 y = 0; y < dst->height; y++)
        BlMemCpy(dst->pPixels + y * dst->width * 4, src->pPixels + (src->width * (top + y) + left) * 4, width << 2);
    offset->x = static_cast<f32>(left);
    offset->y = static_cast<f32>(bottom);
    return 0;
}

// 00117844: 5 passes that give each transparent pixel the average colour of its opaque neighbours (so filtering
// does not bleed black), then the original alpha is put back.
void BlImageUtil_SolidifyPassRGBA8888(u8* dst, u32 width, u32 height, const u8* src)
{
    BlMemCpy(dst, src, height * width * 4);
    for (u32 pass = 0; pass < 5; pass++) {
        for (u32 y = 0; y < height; y++) {
            for (u32 x = 0; x < width; x++) {
                if (src[(y * width + x) * 4 + 3] != 0)
                    continue;
                u32 r = 0;
                u32 g = 0;
                u32 b = 0;
                u32 n = 0;
                const int dx[4] = {-1, 1, 0, 0};
                const int dy[4] = {0, 0, -1, 1};
                for (u32 k = 0; k < 4; k++) {
                    u32 nx = x + dx[k];
                    u32 ny = y + dy[k];
                    if (nx < width && ny < height && dst[(ny * width + nx) * 4 + 3] != 0) {
                        r += dst[(ny * width + nx) * 4];
                        g += dst[(ny * width + nx) * 4 + 1];
                        b += dst[(ny * width + nx) * 4 + 2];
                        n++;
                    }
                }
                if (n != 0) {
                    dst[(y * width + x) * 4] = static_cast<u8>(r / n);
                    dst[(y * width + x) * 4 + 1] = static_cast<u8>(g / n);
                    dst[(y * width + x) * 4 + 2] = static_cast<u8>(b / n);
                    dst[(y * width + x) * 4 + 3] = 0xff;
                }
            }
        }
    }
    for (u32 y = 0; y < height; y++) {
        for (u32 x = 0; x < width; x++)
            dst[(y * width + x) * 4 + 3] = src[(y * width + x) * 4 + 3];
    }
}

// 00118108: a copy with a one pixel border repeated from the edges (so filtering at the edges keeps the edge
// colour). a border on x is added when maxWidth is 0 or at least the (old) dst width plus 2, the same on y.
blErrorCode BlImageUtil_CreateFilterBand(blUncompressedImageData* dst, const blUncompressedImageData* src,
    u32 maxWidth, u32 maxHeight)
{
    if (src->format != kBlPixelFormatRGBA8888)
        return BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
    if (!BlPixelFormatIsByteAligned(src->format))
        return BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
    bool borderX = true;
    bool borderY = true;
    if (maxWidth < dst->width + 2 && maxWidth != 0)
        borderX = false;
    if (maxHeight < dst->height + 2 && maxHeight != 0)
        borderY = false;
    if (dst->pPixels != nullptr)
        free(dst->pPixels);
    dst->width = src->width + (borderX ? 2 : 0);
    dst->height = src->height + (borderY ? 2 : 0);
    dst->format = src->format;
    u32 size = BlCalcPixelBufferSz(dst->format, dst->width, dst->height);
    dst->pPixels = static_cast<u8*>(malloc(size));
    if (dst->pPixels == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    BlMemZero(dst->pPixels, size);
    u32 stride = BlCalcPixelRowStride(src->format, src->width);
    u32 pixel = BlCalcBitsPerPixel(src->format) >> 3;
    if (borderY) {
        u32 x = borderX ? 1 : 0;
        BlMemCpy(BlImageUtil_GetPixelData(dst, x, 0), BlImageUtil_GetPixelData(src, 0, 0), stride);
        BlMemCpy(BlImageUtil_GetPixelData(dst, x, dst->height - 1), BlImageUtil_GetPixelData(src, 0, src->height - 1),
            stride);
    }
    for (u32 y = 0; y < src->height; y++) {
        if (borderX && borderY) {
            BlMemCpy(BlImageUtil_GetPixelData(dst, 1, y + 1), BlImageUtil_GetPixelData(src, 0, y), stride);
            BlMemCpy(BlImageUtil_GetPixelData(dst, 0, y + 1), BlImageUtil_GetPixelData(src, 0, y), pixel);
            BlMemCpy(BlImageUtil_GetPixelData(dst, dst->width - 1, y + 1),
                BlImageUtil_GetPixelData(src, src->width - 1, y), pixel);
        } else if (borderX) {
            BlMemCpy(BlImageUtil_GetPixelData(dst, 1, y), BlImageUtil_GetPixelData(src, 0, y), stride);
            BlMemCpy(BlImageUtil_GetPixelData(dst, 0, y), BlImageUtil_GetPixelData(src, 0, y), pixel);
            BlMemCpy(BlImageUtil_GetPixelData(dst, dst->width - 1, y), BlImageUtil_GetPixelData(src, src->width - 1, y),
                pixel);
        } else if (borderY) {
            BlMemCpy(BlImageUtil_GetPixelData(dst, 0, y + 1), BlImageUtil_GetPixelData(src, 0, y), stride);
        }
    }
    if (borderX && borderY) {
        BlMemCpy(BlImageUtil_GetPixelData(dst, 0, 0), BlImageUtil_GetPixelData(src, 0, 0), pixel);
        BlMemCpy(BlImageUtil_GetPixelData(dst, dst->width - 1, 0), BlImageUtil_GetPixelData(src, src->width - 1, 0),
            pixel);
        BlMemCpy(BlImageUtil_GetPixelData(dst, 0, dst->height - 1), BlImageUtil_GetPixelData(src, 0, src->height - 1),
            pixel);
        BlMemCpy(BlImageUtil_GetPixelData(dst, dst->width - 1, dst->height - 1),
            BlImageUtil_GetPixelData(src, src->width - 1, src->height - 1), pixel);
    }
    return kBlErrorSuccess;
}
