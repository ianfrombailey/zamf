#include "bl_serializer.h"

#include "bl_debug.h"
#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_permdata.h"
#include "bl_resourcemgr.h"
#include "PortSave.h"

#include <string>
#include <vector>

// "BLSZ" read as a little endian word.
static const u32 kSaveMagic = 0x5a534c42;
static const u32 kSaveVersion = 3;

// 003fe82c: three on market type 1.
static u32 s_maxBackups = 20;

// 00133804: the buffer starts with the section count and the string table offset, filled in at the end.
blErrorCode BlSerializeWriter_BeginSave(blSerializeWriter* writer, blStaticBuffer* staticBuffer, u32 value,
                                        u32 stringTableSize)
{
    writer->staticBuffer = staticBuffer;
    blErrorCode error = BlStringTable_Init(&writer->strings, stringTableSize, staticBuffer);
    if (error != kBlErrorSuccess)
        return BlDebug_PushError(error, __FILE__, __LINE__, false);
    writer->sectionCount = 0;
    writer->value = value;
    writer->buffer = BlMutableBuffer_CreateInt(BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer), __FILE__, __LINE__,
                                               staticBuffer);
    u8 header[8] = {};
    BlMutableBuffer_AppendData(writer->buffer, header, sizeof(header));
    return kBlErrorSuccess;
}

// 001338ac
void BlSerializeWriter_AddSection(blSerializeWriter* writer, blSerializeSection* section)
{
    u32 record[5] = {section->id, section->value1, section->value2, section->size, 0};
    BlMutableBuffer_AppendData(writer->buffer, reinterpret_cast<const u8*>(record), sizeof(record));
    BlMutableBuffer_AppendData(writer->buffer, section->data, section->size);
    writer->sectionCount++;
}

// 001338fc: shifts name_bakN up by one and copies the save to name_bak0. port: the caller stores the time, as perm data
// is the game thread's.
void L_BlSerializeWriter_SaveBackup(const char* name)
{
    char from[0x204];
    char to[0x204];
    char documents[0x204];
    if (BlGetCurrentMarketType() == 1)
        s_maxBackups = 3;
    BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
    for (u32 i = s_maxBackups; i != 0; i--) {
        BlStrPrintf(__FILE__, __LINE__, from, sizeof(from), "%s/%s_bak%u", documents, name, i - 1);
        BlStrPrintf(__FILE__, __LINE__, to, sizeof(to), "%s/%s_bak%u", documents, name, i);
        if (BlFileMgr_FileExists(from, 1))
            BlFileMgr_CopyFile(from, to);
    }
    BlStrPrintf(__FILE__, __LINE__, from, sizeof(from), "%s/%s", documents, name);
    BlStrPrintf(__FILE__, __LINE__, to, sizeof(to), "%s/%s_bak0", documents, name);
    if (BlFileMgr_FileExists(from, 1))
        BlFileMgr_CopyFile(from, to);
}

// 00133abc
void BlSerializeWriter_DeleteAllBackups(const char* name)
{
    char path[0x204];
    char documents[0x204];
    PortSave_Wait();
    if (BlGetCurrentMarketType() == 1)
        s_maxBackups = 3;
    BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
    for (u32 i = 0; i < s_maxBackups; i++) {
        BlStrPrintf(__FILE__, __LINE__, path, sizeof(path), "%s/%s_bak%u", documents, name, i);
        if (BlFileMgr_FileExists(path, 1))
            BlFileMgr_DeleteFile(path);
    }
}

// 00133ba0: the copy is saved compressed. a backup is taken at most every 15 minutes. port: the files are written by
// PortSave's thread from a copy of the data, so success here only means queued.
blErrorCode BlSerializeWriter_FinishSave(blSerializeWriter* writer, blStaticBuffer* staticBuffer, const char* name,
                                         const char* copyName)
{
    char documents[0x204];
    char path[0x204];
    char copyPath[0x204];
    if (name == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    u32* header = reinterpret_cast<u32*>(BlMutableBuffer_GetData(writer->buffer));
    header[0] = writer->sectionCount;
    header[1] = BlMutableBuffer_GetSize(writer->buffer);
    blErrorCode error = BlStringTable_SerializeOut(&writer->strings, writer->buffer);
    if (error != kBlErrorSuccess) {
        BlStringTable_Free(&writer->strings);
        BlMutableBuffer_Destroy(writer->buffer);
        return BlDebug_PushError(error, __FILE__, __LINE__, false);
    }
    BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
    BlStrPrintf(__FILE__, __LINE__, path, sizeof(path), "%s/%s", documents, name);
    if (copyName != nullptr)
        BlStrPrintf(__FILE__, __LINE__, copyPath, sizeof(copyPath), "%s/%s", documents, copyName);
    const u8* data = BlMutableBuffer_GetData(writer->buffer);
    std::vector<u8> contents(data, data + BlMutableBuffer_GetSize(writer->buffer));
    BlStringTable_Free(&writer->strings);
    BlMutableBuffer_Destroy(writer->buffer);
    u32 now = BlSecondsSince1970(1);
    bool backup = BlPermData_GetUInt(BlHash("__bl_serializer_lastbackup")) + 900 < now;
    std::string savePath = path;
    std::string saveCopyPath = copyName != nullptr ? copyPath : "";
    std::string saveName = name;
    PortSave_Queue([contents = std::move(contents), savePath, saveCopyPath, saveName, backup] {
        u32 size = static_cast<u32>(contents.size());
        if (BlFileMgr_SaveBlFile(savePath.c_str(), kSaveMagic, kSaveVersion, contents.data(), size, 0, 0, nullptr) !=
            kBlErrorSuccess)
            return false;
        if (!saveCopyPath.empty() && BlFileMgr_SaveBlFile(saveCopyPath.c_str(), kSaveMagic, kSaveVersion,
                contents.data(), size, 1, 0, nullptr) != kBlErrorSuccess)
            return false;
        if (backup)
            L_BlSerializeWriter_SaveBackup(saveName.c_str());
        return true;
    }, false);
    if (backup)
        BlPermData_SetUInt(BlHash("__bl_serializer_lastbackup"), now);
    return kBlErrorSuccess;
}

// 00133df8
void L_BlSerializeReader_GetLoadName(char* text, u32 size, const char* name)
{
    BlStrPrintf(__FILE__, __LINE__, text, size, "__bl_ser_load_%s", name);
}

// 00133e2c: a load that never reached Destroy leaves its marker set.
bool BlSerializeReader_DidCrashOnLoad(const char* name)
{
    char key[0x80];
    L_BlSerializeReader_GetLoadName(key, sizeof(key), name);
    return BlPermData_GetUInt(BlHash(key)) != 0;
}

// 00133e80: -1 when no load was in progress, 0 when a backup load was, -2 for the main file.
int BlSerializeReader_GetLastLoadedAttempt(const char* name)
{
    char key[0x80];
    if (BlGetCurrentMarketType() == 1)
        s_maxBackups = 3;
    L_BlSerializeReader_GetLoadName(key, sizeof(key), name);
    u32 attempt = BlPermData_GetUInt(BlHash(key));
    if (attempt == 0)
        return -1;
    if (attempt < s_maxBackups)
        return 0;
    return -2;
}

// 00133f14
u32 blSerializeReader_GetMaxBackupCount()
{
    return s_maxBackups;
}

// 00133f24: marks the load in perm data until Destroy, so a crash can be seen next launch.
blErrorCode BlSerializeReader_Load(blSerializeReader* reader, const char* name, blStaticBuffer* staticBuffer,
                                   u32 backup)
{
    char key[0x80];
    char path[0x204];
    PortSave_Wait();
    if (BlGetCurrentMarketType() == 1)
        s_maxBackups = 3;
    L_BlSerializeReader_GetLoadName(key, sizeof(key), name);
    reader->loadKey = BlHash(key);
    if (backup == kBlSerializeMainFile) {
        BlStrCpy(path, name, sizeof(path));
        BlPermData_SetUInt(BlHash(key), 0xffffffff);
    } else {
        if (backup >= s_maxBackups)
            return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
        BlStrPrintf(__FILE__, __LINE__, path, sizeof(path), "%s_bak%u", name, backup);
        BlPermData_SetUInt(BlHash(key), backup + 1);
    }
    reader->staticBuffer = staticBuffer;
    u32 capacity = staticBuffer == nullptr ? 0 : BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer);
    reader->buffer = BlMutableBuffer_CreateInt(capacity, __FILE__, __LINE__, staticBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, kSaveMagic, kSaveVersion, reader->buffer, nullptr);
    if (error != kBlErrorSuccess) {
        BlMutableBuffer_Destroy(reader->buffer);
        BlPermData_SetUInt(reader->loadKey, 0);
        return BlDebug_PushError(error, __FILE__, __LINE__, false);
    }
    const u32* header = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(reader->buffer));
    reader->sectionCount = header[0];
    BlStringTable_SerializeIn(&reader->strings, BlMutableBuffer_GetData(reader->buffer) + header[1]);
    reader->readOffset = 8;
    reader->sectionIndex = 0;
    return kBlErrorSuccess;
}

// 00134120
void BlSerializeReader_Destroy(blSerializeReader* reader)
{
    BlPermData_SetUInt(reader->loadKey, 0);
    BlMutableBuffer_Destroy(reader->buffer);
}

// 00134140
bool BlSerializeReader_HasSection(blSerializeReader* reader)
{
    return reader->sectionIndex < reader->sectionCount;
}

// 00134158: data points into the loaded buffer.
void BlSerializeReader_NextSection(blSerializeReader* reader, blSerializeSection* section)
{
    u8* record = BlMutableBuffer_GetData(reader->buffer) + reader->readOffset;
    const u32* words = reinterpret_cast<const u32*>(record);
    section->id = words[0];
    section->value1 = words[1];
    section->value2 = words[2];
    section->size = words[3];
    reader->readOffset += 0x14;
    section->data = record + 0x14;
    reader->readOffset += section->size;
    reader->sectionIndex++;
}
