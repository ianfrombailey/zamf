// network manager: http queue, the asset updater and the app updater json. 0x83d0 bytes on arm. only the members
// used so far are declared, with their arm offsets; the rest of the layout is not decompiled yet.
#pragma once

#include "bl_eventhandler.h"
#include "bl_web.h"
#include "bl_gamecenter.h"
#include "bl_hashtable.h"
#include "bl_jsonprocessor.h"
#include "bl_singleton.h"
#include "bl_updater.h"
#include "bl_stack.h"
#include "bl_msg.h"
#include "bl_facebook.h"
#include "libjson.h"

// a network manager event with one pointer (a friend summary, a game center player). ARM size 0x10.
class blNetworkEvent : public blEvent {
public:
    // 000d86c8
    blNetworkEvent(u32 type, void* data)
    {
        m_type = type;
        m_pData = data;
    }

    void* m_pData; // 0x0c
};

class blNetworkManager : public blSingleton<blNetworkManager>, public blEventHandler<8>, public blJSONProcessor {
public:
    blNetworkManager();
    ~blNetworkManager();
    static void AllocateFacebook();
    static void ReleaseFacebook();
    static void OnConflictingSaveData(blEvent* event);
    static const char** GetGCAchivements();
    int CheckForErrors();
    void UpdateFriends();
    void RefreshFriendInfo();
    static void RequestSelfInfo();
    int UpdateGCLeaderboardScore(u32 leaderboard, u32 score);
    // 000da00c
    char** GetLeaderboardNames() { return &m_pLeaderboardNames; }
    // 000da020
    int NeedsFBLogin() { return m_needsFBLogin; }
    // 000da0cc
    void ClearFBLogin() { m_needsFBLogin = 0; }
    void LogoutFb();
    void LogInFb();
    void LogInGC();
    int GameCenterCheck();
    u32 GetNumFriends();
    const char* GetFriendName(const char* id);
    const char* GetFriendName(u32 index);
    const char* GetFriendAccountID(u32 index);
    // 000da3f0
    const char* GetAccountID() { return m_accountIDSource; }
    void PushJArray_MyIdList();
    int CheckForMessages(BlNetMessageReceiveFunc receive, BlNetMessageTriageFunc triage, const char* uuid);
    int SendMessage(u32 type, const char* recipient, void* data, BlNetMessageSentFunc sent);
    void SendWebRequest(const char* path, blWebRequestType type, BlWebRequestFunc callback, void* unused,
        const char* extra, void* context);
    static void CommandCallback(void* context, const char* command, u32 count, const char** args);
    static void L_UpdaterCb(int ok, u32 pending, void* context, const char* title, const char* message, void* json);
    static void L_DownloadCb(int done, u32 value, void* context);

    static void* s_pFBMgr; // 003ff890

    void Update() override;

    blErrorCode Init(const char* gameId, const char* host, const char* key1, const char* key2, const char* key3,
        const char* key4);
    blErrorCode RegisterGCLeaderboard(const char* name);
    void SetHostAddress(const char* address);
    void SetShouldStartDownloadingPackCb(int (*callback)(void*, u32));
    void SetImmediatelyDownloadPackCb(int (*callback)(void*, u32));
    void* GetWebInterface();
    bool CheckFacebookToken();
    void ValidateFacebookToken(const char* token, u32 unused);
    void TriggerUpdater();
    int WriteFBToken(const char* token);
    // 000da404
    bool IsAppUpdaterJSONAvailable() { return m_pAppUpdaterJSON != nullptr; }
    // 000da41c
    JSONNODE* GetAppUpdaterJSON() { return m_pAppUpdaterJSON; }
    void* GetUpdateMutex();
    void SetProcessingPreload(int processing);
    bool IsForceDownloading();
    int ShouldPreventAppUpdate();
    int CheckAppVersion();
    void ShowUpdatePopup(u32 native);
    void ShowUpdateStore(blEvent* event);

    // 000da3dc
    void ClearAccountIDSource() { m_accountIDSource = nullptr; }
    // 000da3bc: only the first source is kept.
    void SetAccountIDSource(const char* source)
    {
        if (m_accountIDSource == nullptr)
            m_accountIDSource = source;
    }
    // 001aac64
    const char* GetGameCenterName() { return BlGameCenter_GetDisplayName(BlWeb_GetGamecenterMgr(m_pWebInterface)); }
    // 0029b34c
    int IsLoggedInGameCenter() { return BlGameCenter_IsConnected(BlWeb_GetGamecenterMgr(m_pWebInterface)); }
    // 002654c4 (inline copy)
    int IsLoggedInFb() { return BlFacebook_IsConnected(BlWeb_GetFacebookMgr(m_pWebInterface)); }
    // 002654ec (inline copy)
    const char* GetFacebookName() { return BlFacebook_GetMyDisplayName(BlWeb_GetFacebookMgr(m_pWebInterface)); }
    // 0029b374
    const char* GetFacebookID() { return BlFacebook_GetMyRawId(BlWeb_GetFacebookMgr(m_pWebInterface)); }
    f32 GetUpdaterDownloadPercentComplete();
    void LockUpdateMutex();
    void UnlockUpdateMutex();

    // 000bd8b4
    s32 GetUpdaterState() { return m_updaterState; }

    // 0030bf50
    int NewAssetsDownloaded() { return BlUpdater_AssetsAreDirty(m_pUpdater); }

    // 000bd8c8
    void ResetUpdater()
    {
        BlUpdater_ClearAssetsDirty(m_pUpdater);
        json_delete(m_pAppUpdaterJSON);
        m_pAppUpdaterJSON = nullptr;
        m_updaterState = 1;
    }

private:
    char m_localIp[0x80];                            // +40e4
    char m_hostAddress[0x100];                       // +4164
    void* m_pWebInterface;                           // +4264
    void* m_pUpdater;                                // +4268
    void* m_pFileDownloader;                         // +426c
    void* m_pUpdateMutex;                            // +4270
    void* m_pFriendManager;                          // +4274
    blWebInterfaceSetupStruct m_webSetup;            // +4278
    int m_refreshingFriends;                         // +430c
    u32 m_unknown4310;                               // +4310
    void* m_pMessenger;                              // +4314
    u32 m_lastVersionCheck;                          // +4318: seconds since 1970
    int m_versionChecked;                            // +431c
    int m_needsFBLogin;                              // +4320
    u8 m_pad4324[0x4000];
    blStack<void*, 16> m_stack;                      // +8324
    blHashTable<const char*, 4>* m_pLeaderboards;    // +8330
    char* m_pLeaderboardNames;                       // +8334
    const char* m_accountIDSource;                   // +8338: the player uuid the account id comes from
    char m_assetHost[0x80];                          // +833c
    s32 m_updaterState;                              // +83bc
    int m_processingPreload;                         // +83c0
    int (*m_shouldStartDownloadingCallback)(void*, u32); // +83c4
    int (*m_assetNeededCallback)(void*, u32);        // +83c8: the immediately download pack callback
    JSONNODE* m_pAppUpdaterJSON;                     // +83cc
};
