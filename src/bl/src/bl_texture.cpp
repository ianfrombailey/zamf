// texture pixel updates (between bl_text_manager and bl_textureatlas; the object has no asserts).
#include "bl_resourcemgr.h"
#include "bl_textureatlas.h"

#include "GLES2/gl2.h"
#include "bl_func.h"

#include <cstdlib>

// 00405d98: zeros uploaded by BlTexture_ClearPixels.
static u8 s_clearPixels[0x8000];

// 0014006c: rgba_5551 goes up as GL_RGB, as in the original. odd width rgba_4444 goes up a row at a time, the
// source rows padded to an even width.
int BlTexture_ReplacePixels(const blTexture* texture, const blUIntPoint2& position, const blUIntPoint2& size,
    const u8* pixels)
{
    blUIntPoint2 at = position;
    blUIntPoint2 dims = size;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, texture->glName);
    switch (texture->format) {
    case kBlPixelFormatA8:
        glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y, dims.x, dims.y, GL_ALPHA, GL_UNSIGNED_BYTE, pixels);
        break;
    case kBlPixelFormatRGB888:
        glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y, dims.x, dims.y, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        break;
    case kBlPixelFormatRGBA8888:
        glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y, dims.x, dims.y, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        break;
    case kBlPixelFormatRGB565:
        glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y, dims.x, dims.y, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, pixels);
        break;
    case kBlPixelFormatRGBA5551:
        glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y, dims.x, dims.y, GL_RGB, GL_UNSIGNED_SHORT_5_5_5_1, pixels);
        break;
    case kBlPixelFormatRGBA4444:
        if ((dims.x & 1) != 0) {
            for (u32 row = 0; row < dims.y; row++)
                glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y + row, dims.x, 1, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4,
                    pixels + (dims.x + 1) * row * 2);
        } else {
            glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y, dims.x, dims.y, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4,
                pixels);
        }
        break;
    default:
        break;
    }
    return 0;
}

// 001402b4: uploads zeros in blocks of up to 32 KB of rows. a rect taller than one block is left as it is (the
// original returns before the loop when there is a whole block).
int BlTexture_ClearPixels(const blTexture* texture, const blUIntPoint2& position, const blUIntPoint2& size)
{
    blUIntPoint2 at = position;
    blUIntPoint2 dims = size;
    glBindTexture(GL_TEXTURE_2D, texture->glName);
    u32 stride = BlCalcPixelRowStride(texture->format, dims.x);
    u32 blockRows = 0x8000 / stride;
    u32 blocks = dims.y / blockRows;
    u32 rest = dims.y - blockRows * blocks;
    if (blocks != 0)
        return 0;
    GLenum format;
    GLenum type;
    switch (texture->format) {
    case kBlPixelFormatA8:
        format = GL_ALPHA;
        type = GL_UNSIGNED_BYTE;
        break;
    case kBlPixelFormatRGB888:
        format = GL_RGB;
        type = GL_UNSIGNED_BYTE;
        break;
    case kBlPixelFormatRGBA8888:
        format = GL_RGBA;
        type = GL_UNSIGNED_BYTE;
        break;
    case kBlPixelFormatRGB565:
        format = GL_RGB;
        type = GL_UNSIGNED_SHORT_5_6_5;
        break;
    case kBlPixelFormatRGBA5551:
        format = GL_RGB;
        type = GL_UNSIGNED_SHORT_5_5_5_1;
        break;
    case kBlPixelFormatRGBA4444:
        format = GL_RGBA;
        type = GL_UNSIGNED_SHORT_4_4_4_4;
        break;
    default:
        return 0;
    }
    for (u32 i = 0; i < blocks; i++)
        glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y + blockRows * i, dims.x, blockRows, format, type, s_clearPixels);
    glTexSubImage2D(GL_TEXTURE_2D, 0, at.x, at.y + blockRows * blocks, dims.x, rest, format, type, s_clearPixels);
    return 0;
}

// a block of pixels and its format (the original keeps two on the stack).
struct SPixelBlock {
    u8* pPixels;          // 0x00
    u32 width;            // 0x04
    u32 height;           // 0x08
    blPixelFormat format; // 0x0c
};

// 00140728: a 3x3 white block in the far corner, copied (not converted) into the texture's format. only
// rgba_8888 and rgba_4444 textures get pixels; the original leaves the copy's format unset for rgba_8888 and its
// pointer unset for the rest (here: the texture's format, and null).
int BlTexture_FillRadialPixels(const blTexture* texture)
{
    const u32 n = 3;
    blUIntPoint2 position = {texture->width - n, texture->height - n};
    blUIntPoint2 dims = {n, n};
    u32 white[n * n];
    for (u32 i = 0; i < n * n; i++)
        white[i] = 0xffffffff;
    SPixelBlock source;
    source.pPixels = reinterpret_cast<u8*>(white);
    source.width = 3;
    source.height = 3;
    source.format = kBlPixelFormatRGBA8888;
    SPixelBlock copy;
    copy.pPixels = nullptr;
    copy.width = 3;
    copy.height = 3;
    copy.format = texture->format;
    BlCalcPixelBufferSz(source.format, source.width, source.height);
    if (texture->format == kBlPixelFormatRGBA8888) {
        copy.pPixels = static_cast<u8*>(malloc(BlCalcPixelBufferSz(copy.format, copy.width, copy.height)));
        BlMemCpy(copy.pPixels, source.pPixels, BlCalcPixelBufferSz(copy.format, copy.width, copy.height));
    } else if (texture->format == kBlPixelFormatRGBA4444) {
        copy.format = kBlPixelFormatRGBA4444;
        copy.pPixels = static_cast<u8*>(malloc(BlCalcPixelBufferSz(copy.format, copy.width, copy.height)));
        BlMemCpy(copy.pPixels, source.pPixels, BlCalcPixelBufferSz(copy.format, copy.width, copy.height));
    }
    BlTexture_ReplacePixels(texture, position, dims, copy.pPixels);
    if (copy.pPixels != nullptr)
        free(copy.pPixels);
    return 0;
}
