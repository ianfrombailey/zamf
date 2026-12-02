#include "bl_networkmanager.h"
#include "bl_app.h"
#include "bl_web.h"
#include "bl_facebook.h"
#include "bl_stringmanager.h"
#include "bl_popup.h"
#include "bl_func.h"
#include "bl_file.h"
#include "bl_filemgr.h"
#include "bl_file_dl.h"
#include "bl_friend_manager.h"
#include "bl_mutex.h"
#include "bl_networkstatus.h"
#include "bl_socket.h"
#include "bl_buffermanager.h"

// 003ff890
void* blNetworkManager::s_pFBMgr = nullptr;

// 000d84cc: no game center on android.
int BlGameCenter_SendLeaderboardScore(void* gameCenter, const char* leaderboard, u32 score,
    const blFriendDesc** friends, const char* context)
{
    return 0;
}

// 000d8708: the facebook login result.
static void L_FacebookLoginCb(EBlFbLoginResult result, const char* token, u32 value, void* context)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    switch (result) {
    case 1:
        blSingleton<blNetworkManager>::Instance()->ValidateFacebookToken(token, value);
        break;
    case 2:
        popup->ShowOKPopup(blSingleton<blStringManager>::Instance()->GetLocalizedString("Log in Failed", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "A valid account must be provided before logging in to Facebook.", 0x81));
        break;
    case 3:
        popup->ShowOKPopup(blSingleton<blStringManager>::Instance()->GetLocalizedString("Log in Failed", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "Your account has disabled this application from logging in to Facebook. To re-enable it, check "
                "your device settings, turn on Facebook for this application and try again.",
                0x81));
        break;
    case 4:
        popup->ShowOKPopup(blSingleton<blStringManager>::Instance()->GetLocalizedString("Log in Failed", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unable to log in to Facebook at this time.",
                0x81));
        break;
    case 6:
        blSingleton<blNetworkManager>::Instance()->LogInFb();
        break;
    default:
        break;
    }
}

// 000d88f4: the friend summaries: each character of each summary is raised as event 400.
static void L_SummariesCb(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    if (info.status != 200)
        return;
    blNetworkManager* manager = static_cast<blNetworkManager*>(userData->values[8]);
    JSONNODE* root = json_parse(reinterpret_cast<const char*>(info.body));
    JSONNODE* summaries = json_get(root, "summaries");
    for (u32 i = 0;; i++) {
        JSONNODE* summary = json_at(summaries, i);
        if (summary == nullptr)
            break;
        JSONNODE* chars = json_get(summary, "chars");
        for (u32 j = 0;; j++) {
            JSONNODE* character = json_at(chars, j);
            if (character == nullptr)
                break;
            blNetworkEvent event(400, character);
            manager->RaiseEvent(&event);
        }
    }
    json_delete(root);
}

// 000d89c4: game center events 1 and 2 are passed on as 0x193 and 0x194.
static void L_GameCenterEventCallBack(EGameCenterEvent event, void* data, void* context)
{
    blNetworkManager* manager = blSingleton<blNetworkManager>::Instance();
    if (event == 1) {
        blNetworkEvent networkEvent(0x193, data);
        manager->RaiseEvent(&networkEvent);
    } else if (event == 2) {
        blNetworkEvent networkEvent(0x194, data);
        manager->RaiseEvent(&networkEvent);
    }
}

// 0x003fe020: the game center achievement names.
static const char* s_gcAchievements[] = {
    "ZAMF_SLAUGHTER", "ZAMF_WEAPON", "ZAMF_RICH", "ZAMF_LVL10", "ZAMF_DANGER", "ZAMF_INTRO", "ZAMF_BARTER",
    "ZAMF_APOCALYPSE", "ZAMF_SPOON", "ZAMF_LOOK", "",
};

// 000d8a68
blNetworkManager::blNetworkManager()
{
    BlStrCpy(m_localIp, "", 0x80);
    BlStrCpy(m_hostAddress, "", 0x80);
    m_pWebInterface = nullptr;
    m_pUpdater = nullptr;
    m_pFileDownloader = nullptr;
    m_pUpdateMutex = nullptr;
    m_pFriendManager = nullptr;
    m_versionChecked = 0;
    m_lastVersionCheck = 0;
    m_refreshingFriends = 0;
    m_needsFBLogin = 0;
    m_unknown4310 = 0;
    m_pMessenger = nullptr;
    m_pAppUpdaterJSON = nullptr;
    m_pLeaderboards = nullptr;
    m_pLeaderboardNames = nullptr;
    m_accountIDSource = nullptr;
    m_updaterState = 7;
    m_shouldStartDownloadingCallback = nullptr;
    m_assetNeededCallback = nullptr;
    m_pLeaderboardNames = static_cast<char*>(malloc(0x80));
    m_pLeaderboards = new blHashTable<const char*, 4>(4);
    BlMemZero(m_pLeaderboardNames, 0x80);
    BlMemZero(&m_webSetup, sizeof(m_webSetup));
}

// 000d9ac8
bool blNetworkManager::IsForceDownloading()
{
    return BlUpdater_DelayedAssetIsNeededImmediately(m_pUpdater, m_assetNeededCallback, nullptr) != 0;
}

// 000d9b04
f32 blNetworkManager::GetUpdaterDownloadPercentComplete()
{
    if (!IsForceDownloading() && GetUpdaterState() != 5)
        return -1.0f;
    return BlUpdater_GetProgress(m_pUpdater);
}

// 000d9b54
void blNetworkManager::Update()
{
    if (m_updaterState == 6) {
        if (BlFileDownloader_IsDownloadingOrVerifying(m_pFileDownloader) == 0)
            BlUpdater_DownloadDelayedPacksIfNecessary(m_pUpdater, m_shouldStartDownloadingCallback, nullptr);
    } else if (m_updaterState == 1) {
        char url[0x80];
        BlStrPrintf(__FILE__, 0x2e9, url, 0x80, "http://%s/assets", m_assetHost);
        if (BlUpdater_Check(m_pUpdater, url, L_UpdaterCb, this, nullptr) == 0)
            m_updaterState = 1;
        else
            m_updaterState = 2;
    } else if (m_updaterState == 4) {
        if (BlUpdater_NumPendingAssets(m_pUpdater) == 0)
            m_updaterState = 6;
        else if (BlUpdater_GetFiles(m_pUpdater, L_DownloadCb, this) == 0)
            m_updaterState = 1;
        else
            m_updaterState = 5;
    }
    // back on wifi the updater checks again.
    if (m_updaterState == 6 && BlNetworkStatus_GetConnectionType() == 1)
        m_updaterState = 1;
}

// 000da75c
void blNetworkManager::LockUpdateMutex()
{
    BlMutex_Lock(m_pUpdateMutex);
}

// 000da778
void blNetworkManager::UnlockUpdateMutex()
{
    BlMutex_Unlock(m_pUpdateMutex);
}

// 000d348c
void* blNetworkManager::GetWebInterface()
{
    return m_pWebInterface;
}

// 000d8e80
blErrorCode blNetworkManager::Init(const char* gameId, const char* host, const char* key1, const char* key2,
    const char* key3, const char* key4)
{
    BlSocket_GetLocalIp(m_localIp, 0x80);
    BlWebInterfaceSetDefaults(&m_webSetup);
    if (gameId != nullptr)
        BlStrCpy(m_webSetup.facebookAppId, gameId, 0x80);
    BlMemZero(m_assetHost, 0x80);
    if (host != nullptr)
        BlStrCpy(m_assetHost, host, 0x80);
    m_updaterState = 1;
    blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer();
    m_pWebInterface = BlWebInterface_Create(m_webSetup, const_cast<const char**>(GetLeaderboardNames()),
        GetGCAchivements(), 0);
    if (s_pFBMgr != nullptr)
        BlFacebook_RestartWorkerThread(s_pFBMgr);
    s_pFBMgr = BlWebInterface_CreateFB(m_pWebInterface, s_pFBMgr);
    char packs[0x204];
    BlFileMgr_GetDownloadCachePath(packs, 0x204, "/bl/packs");
    m_pFileDownloader = BlFileDownloader_Create(m_pWebInterface, nullptr, nullptr, packs);
    m_pUpdater = BlUpdater_Create(m_pWebInterface, m_pFileDownloader, 0x200, 0x200, packs);
    m_pFriendManager = BlFriendManager_Create(BlWeb_GetGamecenterMgr(m_pWebInterface),
        BlWeb_GetFacebookMgr(m_pWebInterface), 0x200, 10000);
    blSingleton<blBufferManager>::Instance()->SanityCheck();
    char mutexName[0x1f];
    BlStrPrintf(__FILE__, 0x17c, mutexName, 0x1f, "/bl_network_update_%s", BlGetAppName());
    m_pUpdateMutex = BlMutex_Create(mutexName);
    // the server ping, no callback.
    char url[0x80];
    BlStrPrintf(__FILE__, 0x183, url, 0x80, "http://zamf.blammoservers.com/sup");
    blWebRequestUserData userData;
    BlMemZero(&userData, sizeof(userData));
    BlWebRESTRequest(m_pWebInterface, nullptr, url, static_cast<blWebRequestType>(1), nullptr, 0, nullptr,
        userData, nullptr, nullptr, nullptr);
    blNetMessageSettings settings;
    BlNetMessenger_SetDefaults(&settings);
    if (key1 != nullptr)
        BlStrCpy(settings.sendExtra, key1, 0x80);
    if (key2 != nullptr)
        BlStrCpy(settings.checkExtra, key2, 0x80);
    if (key3 != nullptr)
        BlStrCpy(settings.ackExtra, key3, 0x80);
    if (key4 != nullptr)
        BlStrCpy(settings.hashSecret, key4, 0x80);
    BlStrCpy(settings.baseUrl, m_hostAddress, 0x80);
    m_pMessenger = BlNetMessenger_Create(settings, m_pWebInterface, m_pUpdateMutex);
    // a saved facebook token; the file is left open, as in the original.
    char path[0x204];
    BlFileMgr_FindFilePathFromCache(path, 0x204, "fb_token.txt");
    void* file = BlFile_Open(path, static_cast<blFileOpenMode>(1));
    if (file != nullptr) {
        char token[0x204];
        BlMemZero(token, 0x204);
        if (BlFile_ReadLine(file, token, 0x204) == 0)
            BlFacebook_SetAuthToken(BlWeb_GetFacebookMgr(m_pWebInterface), token);
    }
    CheckFacebookToken();
    BlNetworkStatus_Init("www.apple.com");
    BlGameCenter_AddGCEventCallback(BlWeb_GetGamecenterMgr(m_pWebInterface), L_GameCenterEventCallBack, nullptr);
    return kBlErrorSuccess;
}

// 000d9ef0: names go in a 0x20 byte slot at the table's count in bytes, as in the original.
blErrorCode blNetworkManager::RegisterGCLeaderboard(const char* name)
{
    const char* value = name;
    u32 hash = BlHash(name);
    if (m_pLeaderboards->ItemExists(hash))
        return kBlErrorBadOperation;
    m_pLeaderboards->SetItem(hash, value);
    u32 count = m_pLeaderboards->GetNumItems();
    BlStrCpy(m_pLeaderboardNames + count, value, 0x20);
    return kBlErrorSuccess;
}

// 000da2c0
void blNetworkManager::SetHostAddress(const char* address)
{
    BlStrPrintf(__FILE__, __LINE__, m_hostAddress, sizeof(m_hostAddress), "%s", address);
}

// 000da748
void* blNetworkManager::GetUpdateMutex()
{
    return m_pUpdateMutex;
}

// 000da794
void blNetworkManager::SetShouldStartDownloadingPackCb(int (*callback)(void*, u32))
{
    m_shouldStartDownloadingCallback = callback;
}

// 000da7ac
void blNetworkManager::SetImmediatelyDownloadPackCb(int (*callback)(void*, u32))
{
    m_assetNeededCallback = callback;
}

// 0030bf70
void blNetworkManager::SetProcessingPreload(int processing)
{
    m_processingPreload = processing;
}

// 000d95c0: the popup, or the OS dialog when native is set (that one opens the store link).
void blNetworkManager::ShowUpdatePopup(u32 native)
{
    if (native == 0) {
        blPopup::PopUpInformation info;
        info.type = blPopup::kPopUpTypeOK;
        BlStrPrintf(__FILE__, 0x24d, info.title, 0x80,
            blStringManager::Instance()->GetLocalizedString("NEW UPDATE", 0x81));
        BlStrPrintf(__FILE__, 0x24e, info.text, 0x204,
            blStringManager::Instance()->GetLocalizedString(
                "There's a new version of the game available. Please update now to get the latest features!", 0x81));
        BlStrPrintf(__FILE__, 0x24f, info.option1Text, 0x80,
            blStringManager::Instance()->GetLocalizedString("Update Now", 0x81));
        blPopup::SetOption1Callback(&info, this, &blNetworkManager::ShowUpdateStore, nullptr);
        blPopup::Instance()->ShowPopup(blPopup::kPopUpTypeOK, &info);
    } else {
        const char* message = blStringManager::Instance()->GetLocalizedString(
            "There's a new version of the game available. Please update now to get the latest features!", 0x81);
        const char* title = blStringManager::Instance()->GetLocalizedString("NEW UPDATE", 0x81);
        const char* button = blStringManager::Instance()->GetLocalizedString("Update Now", 0x81);
        bool pressed = BlApp_ShowOSPopup(message, title, button);
        if (m_versionChecked != 0 && pressed) {
            m_versionChecked = 0;
            BlOpenUrl("itms-apps://ax.apple.com/WebObjects/MZStore.woa/wa/viewSoftwareUpdate?id=593969214&mt=8");
        }
    }
}

// 000d97f8
void blNetworkManager::ShowUpdateStore(blEvent*)
{
    BlOpenUrl("itms-apps://ax.apple.com/WebObjects/MZStore.woa/wa/viewSoftwareUpdate?id=593969214&mt=8");
}

// 000d9814: at most once a day, compares the live version from the remote constants; a version flagged
// zamfv<version> = true forces the update (8).
int blNetworkManager::CheckAppVersion()
{
    if (m_versionChecked != 0 && BlSecondsSince1970(0) <= m_lastVersionCheck + 86400)
        return 0;
    m_lastVersionCheck = BlSecondsSince1970(0);
    const char* live = BlWeb_RemoteConstStringVal(m_pWebInterface, BlHash("zamf_live_version"), BlGetAppVersion());
    if (BlHash(live) != BlHash(BlGetAppVersion())) {
        char key[128];
        BlStrPrintf(__FILE__, 0x267, key, 0x80, "zamfv%s", BlGetAppVersion());
        for (int i = 0; i < 0x80 && key[i] != '\0'; i++) {
            if (key[i] == '.')
                key[i] = '_';
        }
        const char* forced = BlWeb_RemoteConstStringVal(m_pWebInterface, BlHash(key), "false");
        u32 force = BlHash(forced) == BlHash("true") ? 1 : 0;
        ShowUpdatePopup(force);
        if (force != 0) {
            m_versionChecked = 1;
            m_lastVersionCheck = 0;
            return 8;
        }
    }
    m_versionChecked = 1;
    return 0;
}

// 000d9a14
int blNetworkManager::ShouldPreventAppUpdate()
{
    if (m_processingPreload != 0)
        return 1;
    if (GetUpdaterState() != 6)
        return 1;
    if (BlUpdater_DelayedAssetIsNeededImmediately(m_pUpdater, m_assetNeededCallback, nullptr) != 0)
        return 1;
    return CheckAppVersion() != 0 ? 1 : 0;
}

// 000d884c: the facebook token check result.
static void L_CheckTokenCb(EFacebookCheckTokenResult result, const char* message, void* context)
{
    blNetworkManager* manager = blSingleton<blNetworkManager>::Instance();
    if (result == 0) {
        blNetworkEvent event(0x192, nullptr);
        manager->RaiseEvent(&event);
        manager->ClearFBLogin();
    } else {
        char path[0x204];
        if (BlFileMgr_FindFilePathFromCache(path, 0x204, "fb_token.txt") == 0)
            BlFileMgr_DeleteFile(path);
    }
    manager->UpdateFriends();
}

// 000d9348
bool blNetworkManager::CheckFacebookToken()
{
    return BlFacebook_CheckToken(BlWeb_GetFacebookMgr(m_pWebInterface), L_CheckTokenCb, this);
}

// 000d9380
void blNetworkManager::ValidateFacebookToken(const char* token, u32 unused)
{
    if (token == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Invalid Facebook Token",
            "D_ You must provide a valid token to be validated.");
        return;
    }
    bool valid = false;
    if (WriteFBToken(token) != 0)
        return;
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    if (web == nullptr)
        return;
    void* facebook = BlWeb_GetFacebookMgr(web);
    if (facebook == nullptr)
        return;
    if (BlFacebook_SetAuthToken(facebook, token) == 0)
        valid = blSingleton<blNetworkManager>::Instance()->CheckFacebookToken();
    if (!valid)
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Invalid Facebook Token",
            "D_ The Facebook token failed to pass validation.");
}

// 000d9a00
void blNetworkManager::TriggerUpdater()
{
    m_updaterState = 1;
}

// 000da034
int blNetworkManager::WriteFBToken(const char* token)
{
    if (token == nullptr)
        return 0xb;
    char path[0x204];
    BlFileMgr_FindFilePathFromCache(path, 0x204, "fb_token.txt");
    void* file = BlFile_Open(path, static_cast<blFileOpenMode>(0));
    if (file == nullptr)
        return 0xb;
    BlFile_Write(file, reinterpret_cast<const u8*>(token), BlStrLen(token));
    BlFile_Close(file);
    return 0;
}

// 000d8c64
blNetworkManager::~blNetworkManager()
{
    if (m_pUpdater != nullptr) {
        BlUpdater_Destroy(m_pUpdater);
        m_pUpdater = nullptr;
    }
    if (m_pFileDownloader != nullptr) {
        BlFileDownloader_Destroy(m_pFileDownloader);
        m_pFileDownloader = nullptr;
    }
    if (s_pFBMgr != nullptr)
        BlFacebook_SuspendThread(s_pFBMgr);
    if (m_pWebInterface != nullptr) {
        BlWebInterface_Destroy(m_pWebInterface);
        m_pWebInterface = nullptr;
    }
    if (m_pUpdateMutex != nullptr) {
        BlMutex_Destroy(m_pUpdateMutex);
        m_pUpdateMutex = nullptr;
    }
    if (m_pFriendManager != nullptr) {
        BlFriendManager_Destroy(m_pFriendManager);
        m_pFriendManager = nullptr;
    }
    if (m_pMessenger != nullptr) {
        BlNetMessenger_Destroy(m_pMessenger);
        m_pMessenger = nullptr;
    }
    ReleaseFacebook();
    m_refreshingFriends = 0;
    m_needsFBLogin = 0;
    if (m_pLeaderboardNames != nullptr)
        free(m_pLeaderboardNames);
    if (m_pLeaderboards != nullptr) {
        delete m_pLeaderboards;
        m_pLeaderboards = nullptr;
    }
    if (m_pAppUpdaterJSON != nullptr) {
        json_delete(m_pAppUpdaterJSON);
        m_pAppUpdaterJSON = nullptr;
    }
}

// 000d8e4c
void blNetworkManager::AllocateFacebook()
{
}

// 000d8e50
void blNetworkManager::ReleaseFacebook()
{
    BlFacebook_Destroy(s_pFBMgr);
    s_pFBMgr = nullptr;
}

// 000d8e74
void blNetworkManager::OnConflictingSaveData(blEvent* event)
{
}

// 000d945c: only refresh_friends does anything (validate_objects is compared and ignored).
void blNetworkManager::CommandCallback(void* context, const char* command, u32 count, const char** args)
{
    if (strncmp(command, "refresh_friends", 0xf) == 0)
        blSingleton<blNetworkManager>::Instance()->RefreshFriendInfo();
    strncmp(command, "validate_objects", 0x10);
}

// 000d94a4: the asset check result; a failed check shows the OS popup. the updater json is kept.
void blNetworkManager::L_UpdaterCb(int ok, u32 pending, void* context, const char* title, const char* message,
    void* json)
{
    blNetworkManager* manager = static_cast<blNetworkManager*>(context);
    if (ok == 0) {
        blStringManager* strings = blSingleton<blStringManager>::Instance();
        BlApp_ShowOSPopup(strings->GetLocalizedString("We can't connect to the network. Please check your network connection and try again.", 0x81),
            strings->GetLocalizedString("Can't Connect", 0x81), strings->GetLocalizedString("OK", 0x81));
        manager->m_updaterState = 1;
    } else {
        manager->m_updaterState = 4;
    }
    if (json != nullptr && json_empty(static_cast<JSONNODE*>(json)) == 0) {
        if (manager->m_pAppUpdaterJSON != nullptr)
            json_delete(manager->m_pAppUpdaterJSON);
        manager->m_pAppUpdaterJSON = json_duplicate(static_cast<JSONNODE*>(json));
        blNetworkEvent event(0x195, nullptr);
        manager->RaiseEvent(&event);
    }
}

// 000d9594
void blNetworkManager::L_DownloadCb(int done, u32 value, void* context)
{
    blNetworkManager* manager = static_cast<blNetworkManager*>(context);
    if (done == 0)
        manager->m_updaterState = 1;
    else
        manager->m_updaterState = 6;
}

// 000d99e4
const char** blNetworkManager::GetGCAchivements()
{
    return s_gcAchievements;
}

// 000d9a94: processes every pending updater error; 1 when there was one.
int blNetworkManager::CheckForErrors()
{
    int errors = 0;
    while (BlUpdater_ProcessError(m_pUpdater) != 0)
        errors = 1;
    return errors;
}

// 000d9cd0
void blNetworkManager::UpdateFriends()
{
    BlFriendManager_TriggerUpdate(m_pFriendManager);
}

// 000d9cec: asks the server for the friends' summaries, ten friend ids a request.
void blNetworkManager::RefreshFriendInfo()
{
    m_refreshingFriends = 1;
    u32 count = GetNumFriends();
    if (count == 0)
        return;
    u32 batch = 0;
    JSONNODE* root = nullptr;
    JSONNODE* ids = nullptr;
    for (u32 i = 0; i < count; i++) {
        if (batch == 0) {
            root = json_new(5);
            ids = json_new(4);
            json_set_name(ids, "ids");
        }
        const blFriendDesc* desc = BlFriendManager_GetFriendDesc(m_pFriendManager, i);
        json_push_back(ids, json_new_a("friend_id", desc->id));
        batch++;
        if (batch == 10 || count - 1 == i) {
            json_push_back(root, ids);
            char body[0x800];
            json_char* text = json_write(root);
            strncpy(body, text, 0x800);
            u32 size = BlStrnLen(body, 0x800);
            json_delete(root);
            blWebRequestUserData userData;
            userData.values[0] = nullptr;
            userData.values[9] = nullptr;
            userData.values[8] = this;
            char url[0x100];
            BlStrPrintf(__FILE__, 0x348, url, 0x100, "%s/summaries", m_hostAddress);
            BlWebRESTRequest(m_pWebInterface, m_pUpdateMutex, url, static_cast<blWebRequestType>(2), body, size,
                L_SummariesCb, userData, nullptr, nullptr, nullptr);
            batch = 0;
        }
    }
    m_refreshingFriends = 0;
}

// 000d9ee8
void blNetworkManager::RequestSelfInfo()
{
}

// 000d9f84: 0xd when the leaderboard was not registered.
int blNetworkManager::UpdateGCLeaderboardScore(u32 leaderboard, u32 score)
{
    if (m_pLeaderboards->ItemExists(leaderboard) == 0)
        return 0xd;
    const char* name = *m_pLeaderboards->GetItem(leaderboard);
    return BlGameCenter_SendLeaderboardScore(BlWeb_GetGamecenterMgr(m_pWebInterface), name, score, nullptr, nullptr);
}

// 000da0e0
void blNetworkManager::LogoutFb()
{
    char path[0x204];
    if (BlFileMgr_FindFilePathFromCache(path, 0x204, "fb_token.txt") == 0)
        BlFileMgr_DeleteFile(path);
    BlFacebook_Logout(BlWeb_GetFacebookMgr(m_pWebInterface));
    m_needsFBLogin = 0;
}

// 000da168: a saved token is checked, otherwise the facebook login runs.
void blNetworkManager::LogInFb()
{
    char path[0x204];
    if (BlFileMgr_FindFilePathFromCache(path, 0x204, "fb_token.txt") == 0) {
        void* file = BlFile_Open(path, static_cast<blFileOpenMode>(1));
        u8 token[0x800];
        BlMemZero(token, 0x800);
        BlFile_Read(file, token, BlFile_GetSize(file));
        BlFacebook_SetAuthToken(BlWeb_GetFacebookMgr(m_pWebInterface), reinterpret_cast<const char*>(token));
        BlFile_Close(file);
        CheckFacebookToken();
    } else {
        BlFacebook_DoLogin(BlWeb_GetFacebookMgr(m_pWebInterface), L_FacebookLoginCb, m_pWebInterface, 0);
    }
    m_needsFBLogin = 1;
}

// 000da274
void blNetworkManager::LogInGC()
{
    if (GameCenterCheck() == 0)
        BlGameCenter_LauchExternalApp();
}

// 000da298
int blNetworkManager::GameCenterCheck()
{
    return BlGameCenter_CheckForNeededAuth(BlWeb_GetGamecenterMgr(m_pWebInterface));
}

// 000da300
u32 blNetworkManager::GetNumFriends()
{
    return BlFriendManager_GetCount(m_pFriendManager);
}

// 000da320
const char* blNetworkManager::GetFriendName(const char* id)
{
    const blFriendDesc* desc = BlFriendManager_GetFriendDescFromId(m_pFriendManager, id);
    return desc != nullptr ? desc->name : nullptr;
}

// 000da354
const char* blNetworkManager::GetFriendName(u32 index)
{
    const blFriendDesc* desc = BlFriendManager_GetFriendDesc(m_pFriendManager, index);
    return desc != nullptr ? desc->name : nullptr;
}

// 000da388
const char* blNetworkManager::GetFriendAccountID(u32 index)
{
    const blFriendDesc* desc = BlFriendManager_GetFriendDesc(m_pFriendManager, index);
    return desc != nullptr ? desc->id : nullptr;
}

// 000da430: the player's game center and facebook ids as the id_list array.
void blNetworkManager::PushJArray_MyIdList()
{
    void* array = CreateJArray("id_list");
    if (BlGameCenter_IsConnected(BlWeb_GetGamecenterMgr(m_pWebInterface)) != 0)
        PushJArrayEntry(array, BlGameCenter_GetPlayerIDWithPrefix(BlWeb_GetGamecenterMgr(m_pWebInterface)));
    if (BlFacebook_IsConnected(BlWeb_GetFacebookMgr(m_pWebInterface)) != 0)
        PushJArrayEntry(array, BlFacebook_GetMyIdWithPrefix(BlWeb_GetFacebookMgr(m_pWebInterface)));
    PushJArray(array);
}

// 000da4f8
int blNetworkManager::CheckForMessages(BlNetMessageReceiveFunc receive, BlNetMessageTriageFunc triage,
    const char* uuid)
{
    if (uuid == nullptr || BlStrLen(uuid) == 0)
        return 0;
    return BlNetMessenger_Check(m_pMessenger, receive, triage, uuid, nullptr);
}

// 000da544
int blNetworkManager::SendMessage(u32 type, const char* recipient, void* data, BlNetMessageSentFunc sent)
{
    const char* from = GetAccountID();
    const char* version = IGame::GetAppVersion();
    if (version == nullptr || from == nullptr || recipient == nullptr || data == nullptr)
        return 0;
    if (recipient == nullptr || from == nullptr)
        return 0;
    if (BlStrLen(from) == 0 || BlStrLen(recipient) == 0)
        return 0;
    return BlNetMessenger_Send(m_pMessenger, type, from, recipient, data, version, sent, nullptr);
}

// 000da5e4: posts the built json to host/path.
void blNetworkManager::SendWebRequest(const char* path, blWebRequestType type, BlWebRequestFunc callback, void* unused,
    const char* extra, void* context)
{
    char body[0x4000];
    u32 size = BuildJSON();
    BlStrCpy(body, GetJSONOutput(), 0x4000);
    char url[0x100];
    BlStrPrintf(__FILE__, 0x4e6, url, 0x100, "%s/%s", m_hostAddress, path);
    blWebRequestUserData userData;
    userData.values[8] = context;
    userData.values[0] = nullptr;
    userData.values[9] = nullptr;
    BlWebRESTRequest(m_pWebInterface, m_pUpdateMutex, url, type, body, size, callback, userData, extra, nullptr,
        nullptr);
}
