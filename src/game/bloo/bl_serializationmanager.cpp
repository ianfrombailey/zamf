#include "bl_serializationmanager.h"

#include "bl_buffermanager.h"
#include "bl_cloud.h"
#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_permdata.h"
#include "PortSave.h"

// 003fe100
static const char* s_saveFile = "serialization_data.sav";
// 003fe104
static const char* s_compressedSaveFile = "compressed_serialization_data.sav";
// 003fe108
static const char* s_cloudSaveFile = "zamf_cloudsave.sav";
// 003fe0f8: seconds between cloud uploads.
static f64 s_cloudUploadInterval = 29.0;

int blSerializationManager::s_status;

// 000f3264
void BlCloud_OpenCloudFile(void* file, BlCloudOpenFunc callback, void* context) {}

// 000f3270
void* BlCloud_CreateCloudFileHandle(const char* name)
{
    return nullptr;
}

// 000f327c
void BlCloud_DestroyCloudFileHandle(void* file) {}

// 000f3284
int BlCloud_GetAvailability()
{
    return 0;
}

// 000f328c
blErrorCode BlCloud_MakeLocalFileCloud(void* file, const char* path, BlCloudMakeFunc callback, void* context,
                                       int unknown)
{
    return kBlErrorBadOperation;
}

// 000f32a0
blErrorCode BlCloud_CopyCloudFileToLocal(void* file, const char* path)
{
    return kBlErrorBadOperation;
}

// 000f32b0
int BlCloud_FileExistsOnCloud(void* file)
{
    return 0;
}

// 000f32bc
int BlCloud_FileIsDownloaded(void* file)
{
    return 0;
}

// 000f32c8
int BlCloud_FileIsOpen(void* file)
{
    return 0;
}

// 000f32d4
int BlCloud_LocalVersionIsUploading(void* file)
{
    return 0;
}

// 000f32e0
blErrorCode BlCloud_CopyFileContentsToCloudFile(void* file, const char* path)
{
    return kBlErrorBadOperation;
}

// 000f32f0
int BlCloud_IsVersionConflict(void* file, blCloudConflictDesc* desc)
{
    return 0;
}

// 000f3300
void BlCloud_UseOtherVersion(void* file, u32 version) {}

// 000f330c
void BlCloud_UseCurrentVersion(void* file) {}

// 000f3314
u32 BlCloud_GetLocalVersionModifiedTime(void* file)
{
    return 0;
}

// 000f42c8
static void L_IDontReallyCareWhatHappensNow(int success, void* context, u32 modifiedTime) {}

// 000f439c
static void L_CloudMakeCb(int success, int unknown, const char* path, void* context)
{
    if (success == 0)
        blSerializationManager::s_status = 4;
    else
        blSerializationManager::s_status = 0;
}

// 000f43d0
static void L_CloudOpenCb(int success, void* context, u32 modifiedTime)
{
    if (success == 0)
        blSingleton<blSerializationManager>::Instance()->CreateCloudFile();
    else
        blSingleton<blSerializationManager>::Instance()->CloudFileOpened(modifiedTime);
}

// 000f3410
blSerializationManager::blSerializationManager()
{
    m_nextCloudUpload = 0;
    m_uploadOnOpen = 0;
    m_readCount = 0;
    m_count = 0;
    m_count2 = 0;
    m_readerDone = 1;
    BlMemZero(&m_writer, sizeof(m_writer));
    m_cloudChecked = 0;
    SerializeIn(0);
    if (BlCloud_GetAvailability() == 2) {
        m_pCloudFile = BlCloud_CreateCloudFileHandle(s_cloudSaveFile);
        if (m_pCloudFile == nullptr) {
            m_cloudChecked = 1;
        } else {
            s_status = 5;
            BlCloud_OpenCloudFile(m_pCloudFile, L_CloudOpenCb, nullptr);
        }
    } else {
        m_cloudChecked = 1;
        s_status = 4;
    }
}

// 000f3538
blSerializationManager::~blSerializationManager()
{
    if (BlCloud_GetAvailability() == 2 && m_pCloudFile != nullptr)
        BlCloud_DestroyCloudFileHandle(m_pCloudFile);
    if (m_readerDone == 0)
        BlSerializeReader_Destroy(&m_reader);
}

// 000f35c8: a failed load tries the five backups in turn.
void blSerializationManager::SerializeIn(int compressed)
{
    blSingleton<blBufferManager>::Instance()->SanityCheck();
    blStaticBuffer* buffer = blSingleton<blBufferManager>::Instance()->GetSerializationLoadBuffer();
    blErrorCode error;
    if (compressed == 0)
        error = BlSerializeReader_Load(&m_reader, s_saveFile, buffer, kBlSerializeMainFile);
    else
        error = BlSerializeReader_Load(&m_reader, s_compressedSaveFile, buffer, kBlSerializeMainFile);
    if (error != kBlErrorSuccess) {
        if (error != kBlErrorFileNotFound)
            BlSerializeReader_Destroy(&m_reader);
        blSingleton<blBufferManager>::Instance()->SanityCheck();
        char documents[0x204];
        BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
        u32 i;
        for (i = 0; i < 5; i++) {
            char name[0x40];
            char path[0x204];
            BlStrPrintf(__FILE__, 0x7f, name, sizeof(name), "bak%d.sav", i);
            BlStrPrintf(__FILE__, 0x80, path, sizeof(path), "%s//%s", documents, name);
            if (BlFileMgr_FileExists(path, 1) &&
                BlSerializeReader_Load(&m_reader, name, buffer, kBlSerializeMainFile) == kBlErrorSuccess)
                break;
        }
        if (i >= 5)
            return;
    }
    while (BlSerializeReader_HasSection(&m_reader)) {
        blSerializeSection section;
        BlSerializeReader_NextSection(&m_reader, &section);
        SerializationData* data = &m_sections[m_count];
        data->section = section;
        data->callback.Clear();
        m_count++;
    }
    m_readerDone = 0;
}

// 000f38a0: last minute data is written once, then dropped. backups rotate at most every 5 minutes.
void blSerializationManager::SerializeOut(int force)
{
    blStaticBuffer* primary = blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer();
    blStaticBuffer* secondary = blSingleton<blBufferManager>::Instance()->GetSecondaryLoadBuffer();
    u32 stamp[2];
    stamp[0] = BlSecondsSince1970(1);
    stamp[1] = BlSecondsSince1970(0);
    AddLastMinuteData(BlHash("saveTimeStamp"), 0, 8, reinterpret_cast<const u8*>(stamp));
    blSingleton<blBufferManager>::Instance()->SanityCheck();
    BlSerializeWriter_BeginSave(&m_writer, primary, 0x20, 0x10000);
    for (u32 i = 0; i < m_count; i++)
        BlSerializeWriter_AddSection(&m_writer, &m_sections[i].section);
    blErrorCode error = BlSerializeWriter_FinishSave(&m_writer, secondary, s_saveFile, s_compressedSaveFile);
    for (u32 i = 0; i < m_count; i++) {
        if (m_sections[i].section.id == 0xffffffff) {
            m_sections.RemoveAt(i);
            m_count--;
            i--;
        }
    }
    blSingleton<blBufferManager>::Instance()->SanityCheck();
    u32 lastBackup = BlPermData_GetUInt(BlHash("zamf_bkp_time"));
    if (BlSecondsSinceReferenceDate(0) - (f64)lastBackup > 300.0 && error == kBlErrorSuccess) {
        BlPermData_SetUInt(BlHash("zamf_bkp_time"), (u32)BlSecondsSinceReferenceDate(0));
        PortSave_Queue([] { // port: after the save it copies
            char documents[0x204];
            char from[0x204];
            char to[0x204];
            BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
            for (u32 i = 5; i != 0; i--) {
                BlStrPrintf(__FILE__, 0xcf, from, sizeof(from), "%s/bak%d.sav", documents, i - 1);
                BlStrPrintf(__FILE__, 0xd0, to, sizeof(to), "%s/bak%d.sav", documents, i);
                if (BlFileMgr_FileExists(from, 1))
                    BlFileMgr_CopyFile(from, to);
            }
            BlStrPrintf(__FILE__, 0xd4, from, sizeof(from), "%s/%s", documents, s_compressedSaveFile);
            BlStrPrintf(__FILE__, 0xd5, to, sizeof(to), "%s/bak0.sav", documents);
            if (BlFileMgr_FileExists(from, 1))
                BlFileMgr_CopyFile(from, to);
            return true;
        }, true);
    }
    if (BlCloud_GetAvailability() != 2 || s_status != 0 || m_pCloudFile == nullptr)
        return;
    char path[0x204];
    BlFileMgr_GetDocumentsPath(path, sizeof(path), s_compressedSaveFile);
    if (!BlCloud_FileExistsOnCloud(m_pCloudFile)) {
        if (BlCloud_MakeLocalFileCloud(m_pCloudFile, path, L_CloudMakeCb, nullptr, 0) == kBlErrorSuccess)
            s_status = 1;
    } else if (!BlCloud_FileIsOpen(m_pCloudFile)) {
        if (s_status == 0) {
            BlCloud_OpenCloudFile(m_pCloudFile, L_CloudOpenCb, nullptr);
            s_status = 5;
            m_uploadOnOpen = 1;
        }
    } else {
        bool upload = ((f64)BlSecondsSince1970(1) > m_nextCloudUpload || force != 0) &&
            !BlCloud_LocalVersionIsUploading(m_pCloudFile) && BlCloud_FileIsDownloaded(m_pCloudFile) &&
            !BlCloud_IsVersionConflict(m_pCloudFile, nullptr);
        if (upload && BlCloud_CopyFileContentsToCloudFile(m_pCloudFile, path) == kBlErrorSuccess)
            m_nextCloudUpload = (f64)BlSecondsSince1970(1) + s_cloudUploadInterval;
    }
}

// 000f3da8: the section's id is 0xffffffff and value1 the data id. the data is not copied.
void blSerializationManager::AddLastMinuteData(u32 id, u32 version, u32 size, const u8* data)
{
    SerializationData* entry = &m_sections[m_count];
    entry->section.id = 0xffffffff;
    entry->section.value1 = id;
    entry->section.value2 = version;
    entry->section.size = size;
    entry->section.data = const_cast<u8*>(data);
    m_count++;
}

// 000f3e00
u32 blSerializationManager::GetLastMinuteDataSize(u32 id)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_sections[i].section.id == 0xffffffff && m_sections[i].section.value1 == id)
            return m_sections[i].section.size;
    }
    return 0;
}

// 000f3e90
blSerializeSection* blSerializationManager::FindSection(u32 id, u32 value1)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_sections[i].section.id == id && m_sections[i].section.value1 == value1)
            return &m_sections[i].section;
    }
    return nullptr;
}

// 000f3f20
void blSerializationManager::CheckForSaveFile()
{
    if (m_cloudChecked != 0)
        return;
    if (BlCloud_GetAvailability() != 2) {
        m_cloudChecked = 1;
        return;
    }
    if (m_pCloudFile == nullptr) {
        m_cloudChecked = 1;
        return;
    }
    BlCloud_FileIsDownloaded(m_pCloudFile);
    if (!BlCloud_FileIsOpen(m_pCloudFile)) {
        if (s_status != 5) {
            s_status = 5;
            BlCloud_OpenCloudFile(m_pCloudFile, L_CloudOpenCb, nullptr);
        }
    } else {
        CloudFileOpened(BlCloud_GetLocalVersionModifiedTime(m_pCloudFile));
    }
}

// 000f3fd0: on a conflict the newest version wins. the first check of a downloaded file loads it when nothing was
// read, or reads back the time stamp.
void blSerializationManager::CloudFileOpened(u32 modifiedTime)
{
    blCloudConflictDesc desc;
    BlMemZero(&desc, sizeof(desc));
    if (m_pCloudFile == nullptr) {
        s_status = 4;
        return;
    }
    u32 newest = 0xffffffff;
    if (BlCloud_IsVersionConflict(m_pCloudFile, &desc)) {
        u32 time = modifiedTime;
        for (int i = 0; i < 8; i++) {
            if (desc.versions[i].modifiedTime != 0 && time < desc.versions[i].modifiedTime) {
                newest = i;
                time = desc.versions[i].modifiedTime;
            }
        }
        if (newest == 0xffffffff)
            BlCloud_UseCurrentVersion(m_pCloudFile);
        else
            BlCloud_UseOtherVersion(m_pCloudFile, newest);
    }
    char path[0x204];
    if (m_cloudChecked == 0) {
        if (!BlCloud_FileIsDownloaded(m_pCloudFile))
            return;
        m_cloudChecked = 1;
        s_status = 0;
        if (m_count == 0) {
            BlFileMgr_GetDocumentsPath(path, sizeof(path), s_compressedSaveFile);
            if (BlCloud_CopyCloudFileToLocal(m_pCloudFile, path) == kBlErrorSuccess) {
                if (m_readerDone == 0)
                    BlSerializeReader_Destroy(&m_reader);
                m_readerDone = 1;
                m_count = 0;
                SerializeIn(1);
            }
        } else {
            u32 stamp[2] = {0, 0};
            GetLastMinuteData(BlHash("saveTimeStamp"), 0, stamp, this,
                              &blSerializationManager::OnFileStampVersionConflict);
        }
    } else if (BlCloud_FileIsDownloaded(m_pCloudFile)) {
        s_status = 0;
        if (m_uploadOnOpen != 0) {
            m_uploadOnOpen = 0;
            BlFileMgr_GetDocumentsPath(path, sizeof(path), s_compressedSaveFile);
            if (BlCloud_CopyFileContentsToCloudFile(m_pCloudFile, path) == kBlErrorSuccess)
                m_nextCloudUpload = (f64)BlSecondsSince1970(1) + s_cloudUploadInterval;
        }
    }
}

// 000f42d4
void blSerializationManager::RemoveCloudSave() {}

// 000f42dc: an old time stamp reads as zero.
void blSerializationManager::OnFileStampVersionConflict(blEvent* event)
{
    blSerializeSection* section = static_cast<blSerializationEvent*>(event)->m_pSection;
    BlMemZero(section->data, section->size);
}

// 000f4300
void blSerializationManager::CreateCloudFile()
{
    m_cloudChecked = 1;
    char path[0x204];
    BlFileMgr_GetDocumentsPath(path, sizeof(path), s_compressedSaveFile);
    blErrorCode error = BlCloud_MakeLocalFileCloud(m_pCloudFile, path, L_CloudMakeCb, nullptr, 0);
    if (error != kBlErrorSuccess && error != kBlErrorBadHandle && error == kBlErrorFileNotFound)
        s_status = 0;
}
