// cloud saves. the android build has only these stubs, defined in bl_serializationmanager.cpp.
#pragma once

#include "bl.h"

// ARM size 0x104.
struct blCloudConflictVersion {
    char name[0x100];  // 0x000
    u32 modifiedTime;  // 0x100: 0 for an unused slot
};

// ARM size 0x820.
struct blCloudConflictDesc {
    blCloudConflictVersion versions[8]; // 0x000
};

typedef void (*BlCloudOpenFunc)(int success, void* context, u32 modifiedTime);
typedef void (*BlCloudMakeFunc)(int success, int unknown, const char* path, void* context);

void BlCloud_OpenCloudFile(void* file, BlCloudOpenFunc callback, void* context);
void* BlCloud_CreateCloudFileHandle(const char* name);
void BlCloud_DestroyCloudFileHandle(void* file);
int BlCloud_GetAvailability();
blErrorCode BlCloud_MakeLocalFileCloud(void* file, const char* path, BlCloudMakeFunc callback, void* context,
                                       int unknown);
blErrorCode BlCloud_CopyCloudFileToLocal(void* file, const char* path);
int BlCloud_FileExistsOnCloud(void* file);
int BlCloud_FileIsDownloaded(void* file);
int BlCloud_FileIsOpen(void* file);
int BlCloud_LocalVersionIsUploading(void* file);
blErrorCode BlCloud_CopyFileContentsToCloudFile(void* file, const char* path);
int BlCloud_IsVersionConflict(void* file, blCloudConflictDesc* desc);
void BlCloud_UseOtherVersion(void* file, u32 version);
void BlCloud_UseCurrentVersion(void* file);
u32 BlCloud_GetLocalVersionModifiedTime(void* file);
