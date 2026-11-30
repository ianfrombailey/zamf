// image helpers: pixel access, format conversion and texture file data.
#pragma once

#include "bl.h"

// ARM size 0x10.
struct blUncompressedImageData {
    u8* pPixels;          // 0x00
    u32 width;            // 0x04
    u32 height;           // 0x08
    blPixelFormat format; // 0x0c
};

void BlImageUtil_DebugPrint(const blUncompressedImageData* image);
void BlImageUtil_SetPixelA(u8* pixel, blPixelFormat format, u32 alpha);
u8* BlImageUtil_GetPixelData(blUncompressedImageData* image, u32 x, u32 y);
const u8* BlImageUtil_GetPixelData(const blUncompressedImageData* image, u32 x, u32 y);
int BlImageUtil_LoadPng(const char* path, blUncompressedImageData* image, int flags);
blErrorCode BlImageUtil_SetupExternalBlTextureData(void* buffer, u32 width, u32 height, blPixelFormat format,
    const u8* pixels, const char* directory, u32 flags);
blErrorCode BlImageUtil_SetupBlTextureData(void* buffer, u32 width, u32 height, blPixelFormat format,
    const u8* pixels);
blErrorCode BlImageUtil_Convert(blUncompressedImageData* dst, u32 dstSize, const blUncompressedImageData* src);
void BlImageUtil_FlipVertically(blUncompressedImageData& image);
u32 BlImageUtil_ImageDiff(const blUncompressedImageData& a, const blUncompressedImageData& b);
int BlImageUtil_CreateAlphaStripped(const blUncompressedImageData* src, blUncompressedImageData* dst, blVec2* offset);
void BlImageUtil_SolidifyPassRGBA8888(u8* dst, u32 width, u32 height, const u8* src);
blErrorCode BlImageUtil_CreateFilterBand(blUncompressedImageData* dst, const blUncompressedImageData* src, u32 maxWidth, u32 maxHeight);
