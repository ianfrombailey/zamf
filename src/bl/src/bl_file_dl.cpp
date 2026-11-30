#include "bl_file_dl.h"

#include "bl_debug.h"
#include "bl_directory.h"
#include "bl_file.h"
#include "bl_filemgr.h"
#include "bl_resourcemgr.h"
#include "bl_updater.h"
#include "bl_web.h"
#include "libjson.h"

#include <cstdlib>

enum {
    kDownloadBusy = 1,
    kDownloadIsPack = 2,
    kDownloadVerifying = 4,
};

struct SFileDownloader {
    void* context; // 0x0
    BlFileDownloaderFunc callback; // 0x4
    u32 unused8; // 0x8
    char path[0x204]; // 0xc
    char url[0x204]; // 0x210: only 0x100 is copied
    char md5[0x24]; // 0x414
    u32 downloaded; // 0x438
    u32 size; // 0x43c
    char packDirectory[0x80]; // 0x440
    u32 flags; // 0x4c0
    void* web; // 0x4c4
    BlFileDownloaderPackFunc packCallback; // 0x4c8
    void* packContext; // 0x4cc
};
CHECK_OFFSET(SFileDownloader, md5, 0x414);
CHECK_OFFSET(SFileDownloader, packDirectory, 0x440);
CHECK_OFFSET(SFileDownloader, packContext, 0x4cc);
CHECK_SIZE(SFileDownloader, 0x4d0);

// 00109f88
blErrorCode ExtraFile_CheckStatus(void* downloader, const char* path, const char* md5)
{
    char fileMd5[36];
    if (downloader == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (!BlFileMgr_FileExists(path, 1))
        return kBlErrorFileNotFound;
    BlFileMgr_GetFileMd5(path, fileMd5);
    if (BlStrCmp(fileMd5, md5) != 0)
        return kBlErrorBadHash;
    BlFileMgr_GetFileMd5IncludingHeader(path, fileMd5);
    if (BlStrCmp(fileMd5, md5) != 0)
        return kBlErrorBadHash;
    return kBlErrorSuccess;
}

// 0010a04c
void* BlFileDownloader_Create(void* web, BlFileDownloaderPackFunc packCallback, void* packContext,
                              const char* packDirectory)
{
    SFileDownloader* dl = static_cast<SFileDownloader*>(malloc(sizeof(SFileDownloader)));
    if (dl == nullptr) {
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    if (web == nullptr) {
        if (dl != nullptr)
            free(dl);
        return nullptr;
    }
    BlMemZero(dl, sizeof(SFileDownloader));
    dl->flags = 0;
    if (packDirectory != nullptr)
        BlStrCpy(dl->packDirectory, packDirectory, sizeof(dl->packDirectory));
    dl->web = web;
    dl->packCallback = packCallback;
    dl->packContext = packContext;
    return dl;
}

// 0010a104
blErrorCode BlFileDownloader_Destroy(void* downloader)
{
    if (downloader == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (downloader != nullptr)
        free(downloader);
    return kBlErrorSuccess;
}

// 0010a144: the fetch finished. a good file is checked and moved into place, a pack is then reloaded.
static void L_OnFetchDone(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    char md5[36];
    char name[0x80];
    char tempPath[0x204];
    char packPath[0x204];
    SFileDownloader* dl = static_cast<SFileDownloader*>(userData->values[8]);
    BlFileMgr_StripDirectory(dl->path, name, sizeof(name));
    BlFileMgr_GetTempPath(tempPath, sizeof(tempPath), nullptr);
    BlStrCat(tempPath, "/dls/", sizeof(tempPath));
    BlStrCat(tempPath, name, sizeof(tempPath));
    if (info.status != 200 && info.status != 206 && info.status != 416) {
        dl->flags &= ~kDownloadBusy;
        if (dl->callback != nullptr)
            dl->callback(0, dl->context, dl->path);
        BlUpdater_RaiseError(dl->context, info.status);
        return;
    }
    dl->flags &= ~kDownloadBusy;
    dl->flags |= kDownloadVerifying;
    BlFileMgr_GetFileMd5IncludingHeader(tempPath, md5);
    if (BlStrCmp(md5, dl->md5) != 0) {
        BlFileMgr_DeleteFile(tempPath);
        dl->flags = 0;
        if (dl->callback != nullptr)
            dl->callback(0, dl->context, dl->path);
        return;
    }
    if (BlFileMgr_MoveFile(tempPath, dl->path) != kBlErrorSuccess) {
        BlFileMgr_DeleteFile(tempPath);
        dl->flags = 0;
        if (dl->callback != nullptr)
            dl->callback(0, dl->context, dl->path);
        return;
    }
    if ((dl->flags & kDownloadIsPack) != 0) {
        BlStrCpy(packPath, dl->packDirectory, sizeof(packPath));
        BlStrCat(packPath, "/", sizeof(packPath));
        BlStrCat(packPath, name, sizeof(packPath));
        if (BlResourceMgr_GetLoadedPackFileFromName(BlHash(name)) != nullptr)
            BlResourceMgr_ClosePackFileByName(BlHash(name));
        if (BlResourceMgr_AddPackFile(packPath, 0, 0) != kBlErrorSuccess) {
            BlFileMgr_DeleteFile(dl->path);
            dl->flags = 0;
            if (dl->callback != nullptr)
                dl->callback(0, dl->context, dl->path);
            return;
        }
        if (dl->packCallback != nullptr)
            dl->packCallback(name, dl->packContext);
    }
    dl->flags = 0;
    if (dl->callback != nullptr)
        dl->callback(1, dl->context, dl->path);
}

// 0010a434: not counted. counts the bytes as they arrive.
static void L_OnReadBytes(u32 size, void* context)
{
    SFileDownloader* dl = static_cast<SFileDownloader*>(context);
    dl->downloaded += size;
}

// 0010a458: the size given to the second cat is 0x80, as in the original.
static void L_MakeDownloadDirectory()
{
    char path[0x204];
    BlFileMgr_GetTempPath(path, sizeof(path), nullptr);
    BlStrCat(path, "/dls/", 0x80);
    if (!BlFileMgr_DirectoryExists(path))
        BlDirectory_MakeDirectory(path);
}

// 0010a4d0
int BlFileDownloader_DownloadFile(void* downloader, const char* url, const char* md5, const char* path, u32 size,
                                  BlFileDownloaderFunc callback, void* context, int isPack)
{
    SFileDownloader* dl = static_cast<SFileDownloader*>(downloader);
    blWebRequestUserData userData;
    char tempPath[0x204];
    char name[0x204];
    if (dl == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return 0;
    }
    if ((dl->flags & kDownloadBusy) != 0)
        return 0;
    if ((dl->flags & kDownloadVerifying) != 0)
        return 0;
    if (url == nullptr || md5 == nullptr || path == nullptr)
        return 0;
    dl->downloaded = 0;
    dl->size = size;
    BlStrCpy(dl->url, url, 0x100);
    BlStrCpy(dl->md5, md5, 0x21);
    L_MakeDownloadDirectory();
    BlMemZero(&userData, sizeof(userData));
    userData.values[8] = dl;
    BlFileMgr_GetTempPath(tempPath, sizeof(tempPath), nullptr);
    BlFileMgr_StripDirectory(path, name, sizeof(name));
    BlStrCat(tempPath, "/dls/", sizeof(tempPath));
    BlStrCat(tempPath, name, sizeof(tempPath));
    BlStrCpy(dl->path, path, sizeof(dl->path));
    dl->callback = callback;
    dl->context = context;
    if (BlWebFetchFile(dl->web, dl->url, tempPath, L_OnFetchDone, userData, L_OnReadBytes, dl, 0) == 0)
        return 0;
    if (BlFileMgr_FileExists(tempPath, 1))
        dl->downloaded = BlFile_GetSize(tempPath);
    dl->flags |= kDownloadBusy;
    if (isPack != 0)
        dl->flags |= kDownloadIsPack;
    return 1;
}

// 0010a750: not referenced in this build. asks for a pack url and downloads what the reply names.
void L_GetPakUrlCB(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    char path[0x204];
    SFileDownloader* dl = static_cast<SFileDownloader*>(userData->values[8]);
    dl->flags &= ~kDownloadBusy;
    if (info.status != 200) {
        dl->flags = 0;
        if (dl->callback != nullptr)
            dl->callback(0, dl->context, dl->path);
        return;
    }
    JSONNODE* root = json_parse(reinterpret_cast<const char*>(info.body));
    JSONNODE* localName = json_get(root, "localname");
    JSONNODE* url = json_get(root, "url");
    JSONNODE* md5 = json_get(root, "md5");
    JSONNODE* size = json_get(root, "sz");
    if (url == nullptr || md5 == nullptr || size == nullptr || localName == nullptr) {
        dl->flags = 0;
        if (dl->callback != nullptr)
            dl->callback(0, dl->context, dl->path);
        json_delete(root);
        return;
    }
    u32 bytes = static_cast<u32>(json_as_int(size));
    BlFileMgr_GetDownloadCachePath(path, 0x80, nullptr);
    BlStrCat(path, dl->packDirectory, 0x80);
    BlStrCat(path, "/", 0x80);
    BlStrCat(path, json_as_string(localName), 0x80);
    if (BlFileDownloader_DownloadFile(dl, json_as_string(url), json_as_string(md5), path, bytes, dl->callback,
                                      dl->context, 0) == 0 &&
        dl->callback != nullptr)
        dl->callback(0, dl->context, dl->path);
    json_delete(root);
}

// 0010a950
f32 BlFileDownloader_GetProgress(void* downloader)
{
    SFileDownloader* dl = static_cast<SFileDownloader*>(downloader);
    if (dl == nullptr)
        return 0.0f;
    if (dl->size == 0)
        return 0.0f;
    return static_cast<f32>(dl->downloaded) / static_cast<f32>(dl->size);
}

// 0010a9a8
int BlFileDownloader_IsDownloadingOrVerifying(void* downloader)
{
    SFileDownloader* dl = static_cast<SFileDownloader*>(downloader);
    if (dl == nullptr)
        return 0;
    if ((dl->flags & kDownloadBusy) != 0)
        return 1;
    if ((dl->flags & kDownloadVerifying) != 0)
        return 1;
    return 0;
}
