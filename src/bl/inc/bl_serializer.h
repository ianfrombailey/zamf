// sectioned save files with rotating backups, from bl_serializer.cpp.
#pragma once

#include "bl_stringtable.h"

// a section as written: four words, a zero word, then size bytes of data.
struct blSerializeSection {
    u32 id; // 0x0
    u32 value1; // 0x4
    u32 value2; // 0x8
    u32 size; // 0xc
    u8* data; // 0x10
};

struct blSerializeWriter {
    blStaticBuffer* staticBuffer; // 0x0
    void* buffer; // 0x4: mutable buffer
    blStringTable strings; // 0x8
    u32 sectionCount; // 0x1c
    u32 value; // 0x20: stored and not read
};
CHECK_OFFSET(blSerializeWriter, sectionCount, 0x1c);
CHECK_SIZE(blSerializeWriter, 0x24);

struct blSerializeReader {
    blStaticBuffer* staticBuffer; // 0x0
    void* buffer; // 0x4: mutable buffer
    blStringTable strings; // 0x8
    u32 sectionCount; // 0x1c
    u32 sectionIndex; // 0x20
    u32 readOffset; // 0x24
    u32 loadKey; // 0x28: perm data key that marks a load in progress
};
CHECK_OFFSET(blSerializeReader, loadKey, 0x28);
CHECK_SIZE(blSerializeReader, 0x2c);

// the backup index given to BlSerializeReader_Load to read the main file.
const u32 kBlSerializeMainFile = 0xfffffffe;

blErrorCode BlSerializeWriter_BeginSave(blSerializeWriter* writer, blStaticBuffer* staticBuffer, u32 value,
                                        u32 stringTableSize);
void BlSerializeWriter_AddSection(blSerializeWriter* writer, blSerializeSection* section);
void L_BlSerializeWriter_SaveBackup(const char* name);
void BlSerializeWriter_DeleteAllBackups(const char* name);
blErrorCode BlSerializeWriter_FinishSave(blSerializeWriter* writer, blStaticBuffer* staticBuffer, const char* name,
                                         const char* copyName);
void L_BlSerializeReader_GetLoadName(char* text, u32 size, const char* name);
bool BlSerializeReader_DidCrashOnLoad(const char* name);
int BlSerializeReader_GetLastLoadedAttempt(const char* name);
u32 blSerializeReader_GetMaxBackupCount();
blErrorCode BlSerializeReader_Load(blSerializeReader* reader, const char* name, blStaticBuffer* staticBuffer,
                                   u32 backup);
void BlSerializeReader_Destroy(blSerializeReader* reader);
bool BlSerializeReader_HasSection(blSerializeReader* reader);
void BlSerializeReader_NextSection(blSerializeReader* reader, blSerializeSection* section);
