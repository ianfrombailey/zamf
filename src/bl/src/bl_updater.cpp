#include "bl_updater.h"

#include "bl_debug.h"
#include "bl_file_dl.h"
#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_resourcemgr.h"
#include "bl_web.h"
#include "libjson.h"

#include <cstdlib>

// from bl_app.cpp (game side).
const char* BlGetDeviceLanguage();

struct SUpdaterAsset {
    const char* url; // 0x0
    const char* localName; // 0x4
    const char* md5; // 0x8
    u32 size; // 0xc
    int preInit; // 0x10
    u32 neededAt; // 0x14: -1 for an asset
    u32 neededImmediateAt; // 0x18
    u32 hash; // 0x1c
    int done; // 0x20
};
CHECK_SIZE(SUpdaterAsset, 0x24);

struct SUpdater {
    u32 unused0; // 0x0
    void* web; // 0x4
    u32 totalBytes; // 0x8
    u32 immediateBytes; // 0xc
    u32 doneBytes; // 0x10
    SUpdaterAsset* assets; // 0x14
    u32 maxAssets; // 0x18
    u32 assetCount; // 0x1c
    u32 assetTotal; // 0x20
    SUpdaterAsset* delayed; // 0x24
    u32 maxDelayed; // 0x28
    u32 delayedCount; // 0x2c
    BlUpdaterCheckFunc checkCallback; // 0x30
    void* checkContext; // 0x34
    SUpdaterAsset* current; // 0x38
    int errorCount; // 0x3c
    BlUpdaterGetFilesFunc getFilesCallback; // 0x40
    void* getFilesContext; // 0x44
    JSONNODE* json; // 0x48: kept while the asset strings point into it
    int dirtyCount; // 0x4c
    char directory[0x204]; // 0x50
    void* downloader; // 0x254
    BlUpdaterNeededFunc neededCallback; // 0x258
    void* neededContext; // 0x25c
    int checking; // port: a check is queued or its reply is being read on the web thread
};
CHECK_OFFSET(SUpdater, json, 0x48);
CHECK_OFFSET(SUpdater, downloader, 0x254);

// 00142ca0: the asset list is allocated for maxAssets but its limit is set to maxDelayed, as in the original.
void* BlUpdater_Create(void* web, void* downloader, u32 maxAssets, u32 maxDelayed, const char* directory)
{
    SUpdater* updater = static_cast<SUpdater*>(malloc(sizeof(SUpdater)));
    if (updater == nullptr) {
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    BlMemZero(updater, sizeof(SUpdater));
    updater->web = web;
    updater->assets = static_cast<SUpdaterAsset*>(malloc(maxAssets * sizeof(SUpdaterAsset)));
    if (updater->assets == nullptr) {
        if (updater != nullptr)
            free(updater);
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    updater->assetCount = 0;
    updater->maxAssets = maxDelayed;
    updater->delayed = static_cast<SUpdaterAsset*>(malloc(maxDelayed * sizeof(SUpdaterAsset)));
    if (updater->delayed == nullptr) {
        if (updater->assets != nullptr)
            free(updater->assets);
        if (updater != nullptr)
            free(updater);
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    updater->delayedCount = 0;
    updater->maxDelayed = maxDelayed;
    updater->totalBytes = 0;
    updater->doneBytes = 0;
    updater->immediateBytes = 0;
    updater->dirtyCount = 0;
    updater->errorCount = 0;
    updater->json = nullptr;
    if (directory == nullptr)
        BlFileMgr_GetDownloadCachePath(updater->directory, sizeof(updater->directory), nullptr);
    else
        BlStrCpy(updater->directory, directory, sizeof(updater->directory));
    updater->downloader = downloader;
    return updater;
}

// 00142e10: an asset download finished. current is read before its null check, as in the original.
static void L_OnAssetDone(int ok, void* context, const char* path)
{
    SUpdater* updater = static_cast<SUpdater*>(context);
    if (ok != 0) {
        updater->assetCount--;
        updater->dirtyCount++;
        updater->doneBytes += updater->current->size;
        if (updater->current != nullptr)
            updater->current->done = 1;
    }
    updater->current = nullptr;
    BlUpdater_GetFiles(updater, updater->getFilesCallback, updater->getFilesContext);
}

// 00142e78
void BlUpdater_RaiseError(void* handle, u32 status)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater->assetCount != 0)
        updater->errorCount++;
}

// 00142e98: a delayed pack download finished.
static void L_OnDelayedPackDone(int ok, void* context, const char* path)
{
    SUpdater* updater = static_cast<SUpdater*>(context);
    if (ok != 0 && updater->current != nullptr)
        updater->current->done = 1;
    updater->current = nullptr;
    BlUpdater_GetFiles(updater, updater->getFilesCallback, updater->getFilesContext);
}

// 00142edc: downloads the assets from the last one back; the callback runs once none are left.
int BlUpdater_GetFiles(void* handle, BlUpdaterGetFilesFunc callback, void* context)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    char path[0x204];
    if (updater == nullptr)
        return 0;
    updater->getFilesCallback = callback;
    updater->getFilesContext = context;
    if (updater->assetCount == 0) {
        updater->current = nullptr;
        if (updater->getFilesCallback != nullptr)
            updater->getFilesCallback(1, 0, updater->getFilesContext);
        return 0;
    }
    updater->current = &updater->assets[updater->assetCount - 1];
    BlStrCpy(path, updater->directory, sizeof(path));
    BlStrCat(path, "/", sizeof(path));
    BlStrCat(path, updater->current->localName, sizeof(path));
    if (BlFileDownloader_DownloadFile(updater->downloader, updater->current->url, updater->current->md5, path,
                                      updater->current->size, L_OnAssetDone, updater, 0) == 0)
        return 0;
    return 1;
}

// 00143018
static bool L_AddDelayedPack(SUpdater* updater, const char* localName, const char* url, const char* md5, u32 size,
                             u32 neededAt, u32 neededImmediateAt, u32 hash)
{
    bool added = updater->delayedCount < updater->maxDelayed;
    if (added) {
        SUpdaterAsset* asset = &updater->delayed[updater->delayedCount];
        asset->preInit = 0;
        asset->localName = localName;
        asset->url = url;
        asset->size = size;
        asset->md5 = md5;
        asset->neededAt = neededAt;
        asset->neededImmediateAt = neededImmediateAt;
        asset->done = 0;
        asset->hash = hash;
        updater->delayedCount++;
    }
    return added;
}

// 00143090: neededImmediateAt is left as it was.
static bool L_AddAsset(SUpdater* updater, const char* localName, const char* url, const char* md5, u32 size,
                       int preInit, u32 hash)
{
    bool added = updater->assetCount < updater->maxAssets;
    if (added) {
        SUpdaterAsset* asset = &updater->assets[updater->assetCount];
        asset->preInit = preInit;
        asset->localName = localName;
        asset->url = url;
        asset->size = size;
        asset->md5 = md5;
        asset->neededAt = 0xffffffff;
        asset->done = 0;
        asset->hash = hash;
        updater->assetCount++;
    }
    return added;
}

// 00143104: not referenced in this build. drops the last delayed pack whose name is in path.
[[maybe_unused]] static void L_RemoveDelayedPack(int ok, void* context, const char* path)
{
    SUpdater* updater = static_cast<SUpdater*>(context);
    if (ok == 0)
        return;
    u32 found = 0xffffffff;
    for (u32 i = 0; i < updater->delayedCount; i++) {
        if (strstr(path, updater->delayed[i].localName) != nullptr)
            found = i;
    }
    if (found == 0xffffffff)
        return;
    if (updater->delayedCount > 1)
        updater->delayed[found] = updater->delayed[updater->delayedCount - 1];
    updater->delayedCount--;
}

// 001431b0
int BlUpdater_DownloadDelayedPacksIfNecessary(void* handle, BlUpdaterNeededFunc callback, void* context)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    char path[0x204];
    if (updater == nullptr)
        return 0;
    if (BlFileDownloader_IsDownloadingOrVerifying(updater->downloader) != 0)
        return 0;
    if (callback == nullptr)
        return 0;
    updater->neededCallback = callback;
    updater->neededContext = context;
    for (u32 i = 0; i < updater->delayedCount; i++) {
        SUpdaterAsset* asset = &updater->delayed[i];
        if (asset->done != 0)
            continue;
        u32 at = asset->neededAt;
        BlStrCpy(path, updater->directory, sizeof(path));
        BlStrCat(path, "/", sizeof(path));
        BlStrCat(path, asset->localName, sizeof(path));
        if (callback(context, at) == 0)
            continue;
        blPackFile* pack = BlResourceMgr_GetLoadedPackFileFromName(BlHash(asset->localName));
        bool download = false;
        if (pack == nullptr)
            download = true;
        else if (pack->fileHash != asset->hash)
            download = true;
        if (download && BlFileDownloader_DownloadFile(updater->downloader, asset->url, asset->md5, path,
                                                      asset->size, L_OnDelayedPackDone, updater, 1) != 0) {
            updater->current = asset;
            return 1;
        }
    }
    return 0;
}

// true when name has a language part (name.xx.ext) that is not the device language.
static bool L_IsOtherLanguage(char* name, const char* language)
{
    char* dot = BlStrGetLastCharOccurrence(name, '.');
    if (dot == nullptr)
        return false;
    *dot = '\0';
    if (BlStrGetLastCharOccurrence(name, '.') == nullptr)
        return false;
    return BlStrCmp(language, BlStrGetExtension(name) + 1) != 0;
}

// 00143368: the check reply. lists the changed assets and the delayed packs; the json stays alive for their names.
// 00143b1c is its shared epilogue.
static void L_ReadCheck(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    char path[0x204];
    char name[0x204];
    SUpdater* updater = static_cast<SUpdater*>(userData->values[8]);
    if (info.status != 200) {
        if (updater->checkCallback != nullptr)
            updater->checkCallback(0, 0, updater->checkContext, nullptr, nullptr, nullptr);
        return;
    }
    const char* text = reinterpret_cast<const char*>(info.body);
    if (!json_is_valid(text)) {
        if (updater->checkCallback != nullptr)
            updater->checkCallback(0, 0, updater->checkContext, nullptr, nullptr, nullptr);
        return;
    }
    JSONNODE* root = json_parse(text);
    if (root == nullptr) {
        if (updater->checkCallback != nullptr)
            updater->checkCallback(0, 0, updater->checkContext, nullptr, nullptr, nullptr);
        return;
    }
    updater->json = root;
    JSONNODE* serverTime = json_get(root, "u_ts");
    if (serverTime != nullptr) {
        // server time against now in unix seconds, less the request time.
        f64 offset = json_as_float(serverTime) - (BlSecondsSinceReferenceDate(1) + 978307200.0);
        offset = offset - static_cast<f64>(info.seconds);
        BlSetTimeOffset(offset);
    }
    JSONNODE* consts = json_get(root, "consts");
    if (consts != nullptr)
        BlWeb_UpdateRemoteConstantsFromJSONLibNode(updater->web, consts);
    JSONNODE* assetList = json_get(root, "asset_list");
    if (assetList == nullptr) {
        json_delete(root);
        updater->json = nullptr;
        if (updater->checkCallback != nullptr)
            updater->checkCallback(0, 0, updater->checkContext, nullptr, nullptr, nullptr);
        return;
    }
    JSONNODE* appData = json_get(root, "app_data");
    JSONNODE* item;
    for (int i = 0; (item = json_at(assetList, i)) != nullptr; i++) {
        JSONNODE* md5 = json_get(item, "md5");
        JSONNODE* hash = json_get(item, "hash");
        JSONNODE* preInit = json_get(item, "pre_init");
        JSONNODE* localName = json_get(item, "local_name");
        JSONNODE* url = json_get(item, "url");
        JSONNODE* size = json_get(item, "size");
        if (md5 == nullptr || preInit == nullptr || localName == nullptr || url == nullptr || size == nullptr ||
            hash == nullptr)
            continue;
        BlStrCpy(path, updater->directory, sizeof(path));
        BlStrCat(path, "/", sizeof(path));
        BlStrCat(path, json_as_string(localName), sizeof(path));
        int needed = 1;
        u32 wantHash = static_cast<u32>(json_as_int(hash));
        if (BlFileMgr_FileExists(path, 1)) {
            u32 fileHash = 0;
            BlFileMgr_GetFileHashIncludingHeader(path, &fileHash);
            if (fileHash == wantHash)
                needed = 0;
            else
                BlFileMgr_DeleteFile(path);
        }
        if (needed == 0)
            continue;
        const char* language = BlGetDeviceLanguage();
        BlStrCpy(name, json_as_string(localName), sizeof(name));
        if (L_IsOtherLanguage(name, language))
            continue;
        L_AddAsset(updater, json_as_string(localName), json_as_string(url), json_as_string(md5),
                   static_cast<u32>(json_as_int(size)), json_as_bool(preInit), wantHash);
        updater->totalBytes += static_cast<u32>(json_as_int(size));
    }
    updater->assetTotal = updater->assetCount;
    JSONNODE* delayed = json_get(root, "delayed_packs");
    updater->delayedCount = 0;
    if (delayed != nullptr) {
        for (int i = 0; (item = json_at(delayed, i)) != nullptr; i++) {
            JSONNODE* md5 = json_get(item, "md5");
            JSONNODE* hash = json_get(item, "hash");
            JSONNODE* localName = json_get(item, "local_name");
            JSONNODE* url = json_get(item, "url");
            JSONNODE* size = json_get(item, "size");
            if (md5 == nullptr || localName == nullptr || url == nullptr || size == nullptr || hash == nullptr)
                continue;
            JSONNODE* neededAt = json_get(item, "needed_at");
            JSONNODE* neededImmediateAt = json_get(item, "needed_immediate_at");
            const char* language = BlGetDeviceLanguage();
            BlStrCpy(path, json_as_string(localName), sizeof(path));
            if (L_IsOtherLanguage(path, language))
                continue;
            BlStrCpy(name, updater->directory, sizeof(name));
            BlStrCat(name, "/", sizeof(name));
            BlStrCat(name, json_as_string(localName), sizeof(name));
            int needed = 1;
            u32 wantHash = static_cast<u32>(json_as_int(hash));
            if (BlFileMgr_FileExists(name, 1)) {
                u32 fileHash = 0;
                BlFileMgr_GetFileHashIncludingHeader(name, &fileHash);
                if (fileHash == wantHash)
                    needed = 0;
                else
                    BlFileMgr_DeleteFile(name);
            }
            if (needed != 0)
                L_AddDelayedPack(updater, json_as_string(localName), json_as_string(url), json_as_string(md5),
                                 static_cast<u32>(json_as_int(size)), static_cast<u32>(json_as_int(neededAt)),
                                 static_cast<u32>(json_as_int(neededImmediateAt)), wantHash);
        }
    }
    JSONNODE* titleNode = json_get(root, "update_title");
    JSONNODE* messageNode = json_get(root, "update_msg");
    const char* title = nullptr;
    const char* message = nullptr;
    if (titleNode != nullptr)
        title = json_as_string(titleNode);
    if (messageNode != nullptr)
        message = json_as_string(messageNode);
    if (updater->checkCallback != nullptr)
        updater->checkCallback(1, updater->assetCount, updater->checkContext, title, message, appData);
}

static void L_OnCheckDone(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    L_ReadCheck(info, userData);
    __atomic_store_n(&static_cast<SUpdater*>(userData->values[8])->checking, 0, __ATOMIC_RELEASE);
}

// 00143b50: port: fails while a check runs (the caller tries again), which would free the json that check reads.
int BlUpdater_Check(void* handle, const char* url, BlUpdaterCheckFunc callback, void* context, void* mutex)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    blWebRequestUserData userData;
    if (updater == nullptr)
        return 0;
    if (__atomic_load_n(&updater->checking, __ATOMIC_ACQUIRE) != 0)
        return 0;
    updater->totalBytes = 0;
    updater->doneBytes = 0;
    updater->assetCount = 0;
    BlMemZero(&userData, sizeof(userData));
    updater->checkCallback = callback;
    updater->checkContext = context;
    userData.values[8] = updater;
    if (updater->json != nullptr) {
        json_delete(updater->json);
        updater->json = nullptr;
    }
    __atomic_store_n(&updater->checking, 1, __ATOMIC_RELEASE);
    int queued = BlWebRESTRequest(updater->web, mutex, url, kBlWebRequestGet, nullptr, 0, L_OnCheckDone, userData,
                                  nullptr, nullptr, nullptr);
    if (queued == 0)
        __atomic_store_n(&updater->checking, 0, __ATOMIC_RELEASE);
    return queued;
}

// 00143c1c
bool BlUpdater_DownloadsPending(void* handle)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater == nullptr)
        return false;
    return updater->assetCount != 0;
}

// 00143c3c
blErrorCode BlUpdater_Destroy(void* handle)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (updater->assets != nullptr)
        free(updater->assets);
    if (updater->delayed != nullptr)
        free(updater->delayed);
    if (updater != nullptr)
        free(updater);
    return kBlErrorSuccess;
}

// 00143ca8: returns the error count before taking one off.
int BlUpdater_ProcessError(void* handle)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater == nullptr)
        return 0;
    if (updater->errorCount == 0)
        return 0;
    return updater->errorCount--;
}

// 00143cd8
f32 BlUpdater_GetProgress(void* handle)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater == nullptr)
        return 0.0f;
    if (updater->totalBytes + updater->immediateBytes == 0)
        return 0.0f;
    f32 done = static_cast<f32>(updater->doneBytes);
    if (updater->current != nullptr)
        done = done + static_cast<f32>(updater->current->size) * BlFileDownloader_GetProgress(updater->downloader);
    return done / static_cast<f32>(updater->totalBytes + updater->immediateBytes);
}

// 00143d70
void BlUpdater_ClearAssetsDirty(void* handle)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater != nullptr)
        updater->dirtyCount = 0;
}

// 00143d8c
int BlUpdater_AssetsAreDirty(void* handle)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater == nullptr)
        return 0;
    if (updater->dirtyCount == 0)
        return 0;
    return 1;
}

// 00143db4
u32 BlUpdater_NumPendingAssets(void* handle)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater == nullptr)
        return 0;
    return updater->assetCount;
}

// 00143dd0: also sums the bytes of the packs that are needed now.
int BlUpdater_DelayedAssetIsNeededImmediately(void* handle, BlUpdaterNeededFunc callback, void* context)
{
    SUpdater* updater = static_cast<SUpdater*>(handle);
    if (updater == nullptr || callback == nullptr)
        return 0;
    updater->immediateBytes = 0;
    int needed = 0;
    for (u32 i = 0; i < updater->delayedCount; i++) {
        SUpdaterAsset* asset = &updater->delayed[i];
        if (asset->done == 0 && callback(context, asset->neededImmediateAt) != 0) {
            needed = 1;
            updater->immediateBytes += asset->size;
        }
    }
    return needed;
}
