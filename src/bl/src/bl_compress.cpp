#include "bl_compress.h"

#include "bl_debug.h"
#include "bl_mutablebuffer.h"

// 00104000
u32 BlCompress_GetCompressHeaderSize()
{
    return 4;
}

// 00104008: appends the size word and the deflated data (level 3, 8 KB at a time) to the mutable buffer.
blErrorCode BlCompress_CompressData(void*& buffer, const u8* data, u32 size)
{
    u8 out[8192];
    u32 header = size;
    blErrorCode error = BlMutableBuffer_AppendData(buffer, reinterpret_cast<const u8*>(&header), 4);
    if (error != kBlErrorSuccess)
        return error;
    z_stream stream;
    stream.zalloc = nullptr;
    stream.zfree = nullptr;
    stream.opaque = nullptr;
    if (deflateInit(&stream, 3) != Z_OK)
        return BlDebug_PushError(kBlErrorUnknown, __FILE__, __LINE__, false);
    u32 done = 0;
    while (done < size) {
        u32 chunk = BlMin(size - done, 0x2000u);
        stream.next_in = const_cast<Bytef*>(data + done);
        done += chunk;
        stream.avail_in = chunk;
        do {
            stream.avail_out = sizeof(out);
            stream.next_out = out;
            deflate(&stream, done < size ? Z_NO_FLUSH : Z_FINISH);
            if (BlMutableBuffer_AppendData(buffer, out, sizeof(out) - stream.avail_out) != kBlErrorSuccess) {
                deflateEnd(&stream);
                return BlDebug_PushError(kBlErrorUnknown, __FILE__, __LINE__, false);
            }
        } while (stream.avail_out == 0);
    }
    deflateEnd(&stream);
    return kBlErrorSuccess;
}

// 001041c8
u32 BlCompress_CalcUncompressedSize(const u8* data)
{
    u32 size;
    BlMemCpy(&size, data, 4);
    return size;
}

// 001041dc: one inflate call over the whole input.
blErrorCode BlCompress_UncompressData(u8* dst, u32 dstSize, const u8* data, u32 size)
{
    u32 uncompressedSize = BlCompress_CalcUncompressedSize(data);
    if (dstSize < uncompressedSize)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    z_stream stream;
    stream.zalloc = nullptr;
    stream.zfree = nullptr;
    stream.opaque = nullptr;
    stream.avail_in = 0;
    stream.next_in = nullptr;
    if (inflateInit(&stream) != Z_OK)
        return BlDebug_PushError(kBlErrorUnknown, __FILE__, __LINE__, false);
    stream.avail_in = size - 4;
    stream.next_in = const_cast<Bytef*>(data + 4);
    stream.next_out = dst;
    stream.avail_out = uncompressedSize;
    int result = inflate(&stream, Z_NO_FLUSH);
    inflateEnd(&stream);
    if (result == Z_NEED_DICT || result == Z_DATA_ERROR || result == Z_MEM_ERROR)
        return BlDebug_PushError(kBlErrorUnknown, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 001042cc
blErrorCode BlCompress_BeginUncompress(blUncompressSession& session, u8* dst, u32 dstSize)
{
    session.pDst = dst;
    session.dstSize = dstSize;
    session.stream.zalloc = nullptr;
    session.stream.zfree = nullptr;
    session.stream.opaque = nullptr;
    session.stream.avail_in = 0;
    session.stream.next_in = nullptr;
    session.blockCount = 0;
    if (inflateInit(&session.stream) != Z_OK)
        return BlDebug_PushError(kBlErrorUnknown, __FILE__, __LINE__, false);
    session.stream.avail_out = session.dstSize;
    session.stream.next_out = session.pDst;
    return kBlErrorSuccess;
}

// 00104358
blErrorCode BlCompress_FinishUncompress(blUncompressSession& session)
{
    inflateEnd(&session.stream);
    session.dstSize = 0;
    return kBlErrorSuccess;
}

// 00104378: bytes written for this block; 0 after an error, which also ends the stream.
u32 BlCompress_UncompressNextBlock(blUncompressSession& session, const u8* data, u32 size)
{
    if (session.dstSize == 0)
        return 0;
    u32 before = session.stream.avail_out;
    if (session.blockCount == 0) {
        session.totalSize = BlCompress_CalcUncompressedSize(data);
        session.stream.avail_in = size - 4;
        session.stream.next_in = const_cast<Bytef*>(data + 4);
    } else {
        session.stream.avail_in = size;
        session.stream.next_in = const_cast<Bytef*>(data);
    }
    int result = inflate(&session.stream, Z_NO_FLUSH);
    if (result == Z_MEM_ERROR || result == Z_DATA_ERROR || result == Z_NEED_DICT) {
        inflateEnd(&session.stream);
        return 0;
    }
    session.blockCount++;
    return before - session.stream.avail_out;
}
