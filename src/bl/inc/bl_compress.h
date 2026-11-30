// zlib compression from bl_compress.cpp. compressed data starts with the uncompressed size as a u32.
#pragma once

#include "bl.h"

#include <zlib.h>

// ARM: 0x48 bytes (z_stream is 0x38 there)
struct blUncompressSession {
    u8* pDst;         // 0x00
    u32 dstSize;      // 0x04: 0 once finished
    u32 totalSize;    // 0x08: from the first block's size word
    u32 blockCount;   // 0x0c
    z_stream stream;  // 0x10
};

u32 BlCompress_GetCompressHeaderSize();
blErrorCode BlCompress_CompressData(void*& buffer, const u8* data, u32 size);
u32 BlCompress_CalcUncompressedSize(const u8* data);
blErrorCode BlCompress_UncompressData(u8* dst, u32 dstSize, const u8* data, u32 size);
blErrorCode BlCompress_BeginUncompress(blUncompressSession& session, u8* dst, u32 dstSize);
blErrorCode BlCompress_FinishUncompress(blUncompressSession& session);
u32 BlCompress_UncompressNextBlock(blUncompressSession& session, const u8* data, u32 size);
