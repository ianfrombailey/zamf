// the goal list hud: the todo and social panels, the active goal, queued updates and incoming calls
// (todo_hud.cpp). members only as used; ARM offsets in comments.
#pragma once

#include "bl.h"
#include "Decomp.h"
#include "bl_guardedarray.h"
#include "bl_queue.h"
#include "bloo/bl_callbackwrapper.h"
#include "bloo/bl_hud.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_networkmanager.h"
#include "bl_mutablearray.h"
#include "zf_eventmanager.h"
#include "decorator_player.h"
#include "character_base.h"
#include "zf_multiplayer.h"
#include "achievement_manager.h"
#include "bl_teammanager.h"

class blCarousel;
class blQuestsController;
class blSceneObject;
class blEvent;
class blLevelObject;
struct blQuestTodoGroup;
struct blQuestTodoGoal;
namespace bloo { struct blGraphNode; }

// run22: ZFMultiplayer::SMPPlayerData moved to zf_multiplayer.h (run34).

// run24: the used members of an achievement (achievement_manager.h only declares it). ARM size not known.
struct AchievementManager::SAchievementData {
    struct SRewardData {
        DPlayer::EPlayerReward_Type type; // 0x0
        u32 amount;                       // 0x4
    };
    u32 id;                                // 0x000: a hash
    char name[0x80];                       // 0x004: a string key
    char description[0x100];               // 0x084: a string key
    u32 flag;                              // 0x184: counted by GetFlagCount
    u32 target;                            // 0x188: the count that completes it
    u32 numRewards;                        // 0x18c
    blGuardedArray<SRewardData, 4> rewards; // 0x190
    u32 icon;                              // 0x1b0: a ui sprite
};

class TodoHud : public Hud {
public:
    enum Notice_Flag {
        kNotice3 = 3,
    };

    // a queued update or call: what it shows, its data and the callback run when it is done. ARM size 0x14.
    struct SQueuedItem {
        SQueuedItem();
        SQueuedItem(const SQueuedItem& other);
        ~SQueuedItem();
        SQueuedItem& operator=(const SQueuedItem& other);

        u32 type;                   // 0x0
        const void* pData;          // 0x4
        blCallbackWrapper callback; // 0x8
    };

    // a pending collectable, spawned again after a reload. ARM size 0xc.
    struct SCollectionData {
        u32 id;                          // 0x0
        DPlayer::EPlayerReward_Type type; // 0x4: 4 for an item
        u32 count;                       // 0x8: the item for an item
    };

    // the saved pending collectables (todo_pending_collection). ARM size 0x304.
    struct SSaveData {
        u32 count;                                   // 0x0
        blGuardedArray<SCollectionData, 64> items;   // 0x4
    };

    // a contact plate of the friends tab. ARM size not known.
    struct SContactPlate {
        blSceneObject* pScene;                      // 0x0
        blSceneObject* pIcon;                       // 0x4
        const ZFMultiplayer::SMPPlayerData* pData; // 0x8
    };

    // a player invited to the team. ARM size 8.
    struct SInviteData {
        u32 player; // 0x0: the uuid hashed
        u32 time;   // 0x4: seconds since the reference date
    };

    // a line of the open active plate. ARM size 0xc.
    struct ActiveTodoElement {
        blSceneObject* pUnknown0; // 0x0
        blSceneObject* pUnknown4; // 0x4
        blSceneObject* pCheck;    // 0x8: shown for the completed goal
    };

    // a team plate of the leaderboard. ARM size 0x1c.
    struct STeamPlate {
        u32 player;            // 0x0: the member's uuid hashed
        blSceneObject* pScene; // 0x4
        blSceneObject* pName;  // 0x8
        blSceneObject* pScore; // 0xc
        blSceneObject* pRank;  // 0x10
        blSceneObject* pIcon;  // 0x14: the team icon (or symbol)
        u8 m_pad18[0x4];
    };

    // a plate of the achievements tab. ARM size not known.
    struct SAchievementPlate {
        blSceneObject* pScene; // 0x0
        blSceneObject* pIcon;  // 0x4
        blSceneObject* pTitle; // 0x8
        blSceneObject* pBar;   // 0xc
        blSceneObject* pText;  // 0x10: the percent or COMPLETE!
        AchievementManager::SAchievementData* pData; // 0x14
    };

    // a line of a goal plate. ARM size 0xc.
    struct SGoalEntry {
        blSceneObject* pText;     // 0x0
        blSceneObject* pCheckBox; // 0x4
        blSceneObject* pCheck;    // 0x8: null unless the goal is done
    };

    // a plate of the goals tab. ARM size 0x50.
    struct SGoalPlate {
        blSceneObject* pScene;          // 0x0
        blSceneObject* pIcon;           // 0x4: the icon when not selected
        blSceneObject* pSelectedIcon;   // 0x8
        blSceneObject* pBar;            // 0xc
        blSceneObject* pBox;            // 0x10: the nine patch holding the entries
        blSceneObject* pTitle;          // 0x14
        blSceneObject* pTimer;          // 0x18
        blSceneObject* pReward;         // 0x1c
        blSceneObject* pProgress;       // 0x20
        const blQuestTodoGroup* pGroup; // 0x24
        u32 numEntries;                 // 0x28
        blGuardedArray<SGoalEntry, 3> entries; // 0x2c
    };

    // the active goal: a copy of its blQuestTodoGroup (0x6c); only the used members are named.
    struct SGoal {
        u32 id; // 0x0: -1 for none
        u8 m_pad4[0x8];
        const char* name; // 0xc
        u8 m_pad10[0x20];
        u32 numGoals;            // 0x30
        blQuestTodoGoal* goals;  // 0x34
        s32 expirySecs;          // 0x38: -1 for none
        u8 m_pad3C[0x30];
    };

    TodoHud();
    virtual ~TodoHud();
    virtual void Init();

    void CreateMainPanel();
    void CreateSocialTopPanel();
    void CreateTodoPanel();
    void CreateMoreInfoPlateRef();
    void ProcessTeamPlates(blEvent* event);
    void OnClosedActive(blEvent* event);
    void SetSocialTopBar(u32 tab, const char* title);
    void ShowLoadingText(const char* text);
    SContactPlate* CreateContactPlate(const ZFMultiplayer::SMPPlayerData* data, int unknown);
    void DisplayCharacter(blLevelObject* object, u32 level, const CharacterBase::SCustomization* customization,
        u32 weaponID);
    void OnSelectContact(blEvent* event);
    void OnSelectTeamPlate(blEvent* event);
    void CreateReferences();
    void SetGroupScore(u32 score);
    void SetGroupRank(u32 rank);
    void OnGoalComplete(blEvent* event);
    void OnQuestStarted(blEvent* event);
    void OnQuestComplete(blEvent* event);
    void OnQuestFailed(blEvent* event);
    void OnGoalProgress(blEvent* event);
    void IntroduceActive();
    void OnGroupInviteSuccess(blEvent* event);
    void OnGroupInviteFailed(blEvent* event);
    void TeamNameKeyboardDismissed(blEvent* event);
    void OnKickPlayer(blEvent* event);
    void OnLeaveTeam(blEvent* event);
    void OnOpenActive(blEvent* event);
    void AddPendingCollectionData(u32 id, u32 hash, u32 count, DPlayer::EPlayerReward_Type type);
    void RemovePendingCollectionData(u32 id);
    void ClearPendingCollectables();

    void ClearCalls();
    // 002de8a8
    int IsShowingCall() { return m_unknown7D4; }
    void ClearActive();
    // added by main for ZFQuests (run 21: keep, write the bodies).
    blSceneObject* GetMainPanel();
    void ShowUpdate(const blQuestTodoGroup* group, int completed, int newGoal);
    void ShowCall();
    // 002d7610 (ZFQuests): shows the call now when nothing else is shown, else queues it once per data.
    template <class T> void ShowCall(T* object, void (T::*method)(blEvent*), void* data)
    {
        if (m_unknown7D4 == 0 && m_unknown7D0 == 0) {
            m_pCallData = data;
            ShowCall();
            m_callCallback.Clear();
            m_callCallback.Bind(object, method);
            return;
        }
        if (m_pCallData == data)
            return;
        if (m_calls.GetNumItems() != 0) {
            blQueue<SQueuedItem, 4> calls(m_calls);
            for (;;) {
                if (calls.GetNumItems() == 0)
                    break;
                SQueuedItem item(*calls.Peek());
                if (item.pData == data)
                    return;
                calls.Pop();
            }
        }
        SQueuedItem item;
        item.type = 2;
        item.pData = data;
        item.callback.Bind(object, method);
        m_calls.Push(item);
    }

    SGoal* GetActiveGoal();
    int IsBusy();
    int IsOpen();
    void ClearAll(int unknown);
    void SlideHudOut();
    void RefreshTracking();
    void RaiseNotice(Notice_Flag flag);
    int HandleBackKey();
    void SlideHudIn();
    blRect GetCurrentActiveGoalBounds();
    void RegisterForEvents(blQuestsController* quests);
    void RefreshActiveHud();
    void SpawnPendingCollectables();
    void CloseTodoOrSocial();
    void DismissCall();

    void OnShowGoals(blEvent* event);
    void OnShowContacts(blEvent* event);
    void OnEnableTouch(blEvent* event);
    void OnShowInventory(blEvent* event);
    void OnShowMerchant(blEvent* event);
    void OnSwitchTab(blEvent* event);
    void OnTeamAPIDataReady(blEvent* event);
    void OnMoreInfoPlateOutroComplete(blEvent* event);
    void EnableCarouselItems(blSceneObject* container, f32 fade);
    void RefreshFacebook(blEvent* event);
    void OnQuitCancel(blEvent* event);
    void OnActiveIntroduced(blEvent* event);
    void OnActiveExpanded(blEvent* event);
    void OnProgressScrolled(blEvent* event);
    void CompletedGoal(const blQuestTodoGoal* goal);
    void ProcessTeam(blEvent* event);
    void PlayerInfoAvailable(blEvent* event);
    void OnLeaderboardAPIDataReady(blEvent* event);
    void LeaderBoardTeamsReady(blEvent* event);
    void PopulateLeaderboardTab(blEvent* event);
    void OnTimerTick(blEvent* event);
    void OnHideUpdate(blEvent* event);
    void ProcessQueue(blEvent* event);
    void OnFindTeamSelected(blEvent* event);
    void OnTeamListDataAvailable(blEvent* event);
    void QueueAchievemnt(AchievementManager::SAchievementData* data);
    void OnHideMoreInfoPlate(blEvent* event);
    void OnRefreshActive(blEvent* event);
    void OnConflictingData(blEvent* event);
    void SwitchLeaderboards(blEvent* event);
    void PopulateFriendsTab(blEvent* event);
    void RequestLeaderboardData(u32 board);
    void PopulatePage();
    void ClearPage(int unknown);
    void OnReturnToTeamSelected(blEvent* event);
    void OnTeamSettingsSelected(blEvent* event);
    void OnCreateTeamCancelled(blEvent* event);
    void OnHideGoalsOrContacts(blEvent* event);
    void OnTweenComplete(blEvent* event);
    void HidePagesAndRefreshButtons();
    void OnSigninFacebook(blEvent* event);
    void OnLaunchGameCircle(blEvent* event);
    void OnSigninGamecenter(blEvent* event);
    void RefreshFacebookOnNextUpdate(blEvent* event);
    void RefreshGamecenterOnNextUpdate(blEvent* event);
    void OnShareQuest(blEvent* event);
    void ExpandTouchArea();
    void CollapseTouchArea();
    void CheckMarkAnimPartTwo(blEvent* event);
    void RefreshOpenActive(blEvent* event);
    void OnActiveCollapsed(blEvent* event);
    void OnCloseActive(blEvent* event);
    void APIDataReturned(u32 type);
    void OnFriendAPIDataReady(blEvent* event);
    void OnSearchAPIDataReady(blEvent* event);
    void OnFadeOutQuit(blEvent* event);
    void SetSearchText(const char* text);
    void OnToggleGlobalTeams(blEvent* event);
    void OnToggleGlobalIndividuals(blEvent* event);
    void RefreshMyTeamData();
    void OnMyTeamInfoUpdated(blEvent* event);
    void APITimeout(blEvent* event);
    void HideLoadingText();
    void ShowInviteGroup(blEvent* event);
    void InviteCallBack(blEvent* event);
    void OnPickUpCall(blEvent* event);
    void SlideOutCompleteCallBack(blEvent* event);
    void OnExpandTeamInfo(blEvent* event);
    void HideActive();
    // a message for the update slot. ARM size not known (0x100 at least).
    struct SMessage {
        char title[0x80]; // 0x00
        char text[0x80];  // 0x80
    };
    void Update();
    void OnOpenedActive(blEvent* event);
    void ShowMessage(SMessage* message);
    void OnTouchQuitEpisode(blEvent* event);
    void EnqueueTodoItem(const SQueuedItem& item);
    void OnTouchComplete(blEvent* event);
    void OnTouchCollectAchievement(blEvent* event);
    void OnCreateTeamConfirmed(blEvent* event);
    void OnSearchTeamSelected(blEvent* event);
    void OnTeamNotFound(blEvent* event);
    void OnJoinTeamSelected(blEvent* event);
    void NamePlayer(blEvent* event);
    void OnTeamNameFieldFocused(blEvent* event);
    void SetGroupMemeberCount(const ZFMultiplayer::SGroup* group);
    void OnLeaderboardAPIGroupDataReady(blEvent* event);
    void ProcessGroupInvite(const char* group, const char* inviter);
    void OnMenuConfirm(blEvent* event);
    void SetGroupIcon(u32 icon, u32 background, u32 iconColour, u32 backgroundColour);
    void RefreshGamecenter(blNetworkEvent* event);
    // run25
    void OnAskForHelp(blEvent* event);
    void OnCreateTeamSelected(blEvent* event);
    void OnInviteToGroup(blEvent* event);
    void OnSendMessage(blEvent* event);
    void OnSelectGoal(blEvent* event);
    void OnTouchMoreAchievementInfo(blEvent* event);
    void OnTouchMoreContactInfo(blEvent* event);
    void PopulateSearchTab();
    void PopulateTeamTab(blEvent* event);
    // run26
    SGoalPlate* CreateGoalPlate(const blQuestTodoGroup* group);
    SAchievementPlate* CreateAchievementPlate(AchievementManager::SAchievementData* data);
    blSceneObject** CreateProgressPlate();
    STeamPlate* CreateTeamPlate(u32 type, const ZFMultiplayer::SGroup* group,
        const ZFEventManager::SEventRanking& ranking, u32 index, u32 hash, u32 unknown2);

    blQueue<SQueuedItem, 16> m_queue;    // +18: updates
    blQueue<SQueuedItem, 4> m_calls;     // +160: incoming calls
    blSceneObject* m_pUnknown1B8;        // +1b8
    blSceneObject* m_pUnknown1BC;        // +1bc
    blSceneObject* m_pUpdateIcon;        // +1c0: temp_icon
    blSceneObject* m_pUnknown1C4;        // +1c4: achievement_general
    blSceneObject* m_pSectionText;       // +1c8
    blSceneObject* m_pUpdateTitle;       // +1cc
    blSceneObject* m_pUpdateDescription; // +1d0
    blSceneObject* m_pProgressBar;       // +1d4
    blSceneObject* m_pCompleteText;      // +1d8
    blSceneObject* m_pProgressText;      // +1dc
    blSceneObject* m_pNotices[4];        // +1e0: goals, contacts, inventory, premium
    blSceneObject* m_pCallTitle;         // +1f0
    blSceneObject* m_pCallDescription;   // +1f4
    blCallbackWrapper m_callCallback;    // +1f8
    const void* m_pCallData;             // +204: the data of the call shown
    blSceneObject* m_pGamecenterName;    // +208
    blSceneObject* m_pFacebookName;      // +20c
    blSceneObject* m_pUnknown210;        // +210
    blSceneObject* m_pSocialTop;         // +214: the social top bar and its buttons
    blSceneObject* m_pSocialTitle;       // +218
    blSceneObject* m_pUnknown21C;        // +21c
    blSceneObject* m_pUnknown220;        // +220
    blSceneObject* m_pUnknown224;        // +224
    blSceneObject* m_pUnknown228;        // +228
    blSceneObject* m_pSearchText;        // +22c
    blSceneObject* m_pUnknown230;        // +230
    blSceneObject* m_pLoadingText;       // +234
    blSceneObject* m_pPlayerLevel;       // +238
    blSceneObject* m_pUnknown23C;        // +23c
    blLevelObject* m_pUnknown240;        // +240
    blLevelObject* m_pCharacter;         // +244: the character shown for the selected contact
    blCarousel* m_pCarousel;             // +248
    blVec2 m_panelPos;                   // +24c: the main panel's position
    blVec2 m_panelHiddenPos;             // +254: 150 below it
    blVec2 m_unknown25C;                 // +25c: the active plate's shown position
    f32 m_activeX;                       // +264: the active plate's x when collapsed
    f32 m_activeY;                       // +268
    int m_activeState;                   // +26c: 0 hidden, 2 closing, 4 collapsed
    int m_unknown270;                    // +270
    int m_refreshQueued;                 // +274: OnRefreshActive is on the timer
    int m_activeFailed;                  // +278
    int m_activeCompleted;               // +27c
    SGoal m_activeGoal;                  // +280: a copy of the active blQuestTodoGroup
    blSceneObject* m_pActive;            // +2ec: the active goal plate
    blSceneObject* m_pActiveAmbient;     // +2f0
    blSceneObject* m_pActiveButton;      // +2f4
    blSceneObject* m_pUnknown2F8;        // +2f8
    blSceneObject* m_pUnknown2FC;        // +2fc
    blSceneObject* m_pUnknown300;        // +300
    blSceneObject* m_pUnknown304;        // +304
    int m_unknown308;                    // +308
    blGuardedArray<ActiveTodoElement, 5> m_activeElements; // +30c
    SSaveData m_save;                    // +348: todo_pending_collection
    STeamCreationInfo m_teamCreation;    // +64c
    const ZFMultiplayer::SMPPlayerData* m_pSelectedContact; // +76c
    blSceneObject* m_pUnknown770;        // +770: hidden on the todo tabs
    blSceneObject* m_pAchievementIcon;   // +774: created for the more info plate
    blSceneObject* m_pAchievementName;   // +778
    blSceneObject* m_pAchievementDescription; // +77c
    blSceneObject* m_pAchievementRewards; // +780
    blSceneObject* m_pAchievementProgress; // +784: the percent or COMPLETE
    blSceneObject* m_pAchievementBar;    // +788
    blSceneObject* m_pContactName;       // +78c: the more info plate's name
    blSceneObject* m_pUnknown790;        // +790: the contact plate's help text
    blSceneObject* m_pKickText;          // +794
    blSceneObject* m_pContactLevel;      // +798
    blSceneObject* m_pSendMessageText;   // +79c
    blSceneObject* m_pRequestHelpText;   // +7a0
    blSceneObject* m_pHelpTitle;         // +7a4: Ask for Help
    int m_unknown7A8;                    // +7a8
    int m_unknown7AC;                    // +7ac
    int m_unknown7B0;                    // +7b0
    int m_unknown7B4;                    // +7b4: the friends tab shown
    int m_unknown7B8;                    // +7b8: the leaderboards tab shown
    int m_unknown7BC;                    // +7bc
    int m_unknown7C0;                    // +7c0: the social tab shown
    int m_unknown7C4;                    // +7c4
    int m_unknown7C8;                    // +7c8
    int m_unknown7CC;                    // +7cc
    int m_unknown7D0;                    // +7d0: an update is shown
    int m_unknown7D4;                    // +7d4: a call is shown
    int m_tweening;                      // +7d8
    int m_unknown7DC;                    // +7dc
    int m_unknown7E0;                    // +7e0
    int m_unknown7E4;                    // +7e4: -1 at start
    int m_unknown7E8;                    // +7e8: -1 at start
    char m_searchName[0x14];             // +7ec: the team name typed
    u8 m_unknown800[0x6c];               // +800
    u32 m_teamPlateCount;                // +86c
    blGuardedArray<STeamPlate, 64> m_teamPlates; // +870
    int m_unknownF70;                    // +f70: the goal plate count
    blGuardedArray<SGoalPlate*, 12> m_goalPlates; // +f74
    int m_unknownFA4;                    // +fa4: the achievement plate count
    blGuardedArray<SAchievementPlate*, 128> m_achievementPlates; // +fa8
    blSceneObject** m_ppUnknown11A8;     // +11a8: a plate whose first member is its scene (quit button)
    u32 m_contactCount;                  // +11ac
    blGuardedArray<SContactPlate*, 50> m_contacts; // +11b0
    blGuardedArray<CHudElement*, 2> m_panels; // +1278: the main panel first
    u32 m_inviteCount;                   // +1280
    blGuardedArray<SInviteData, 50> m_invites; // +1284: the players invited and when
    u32 m_trackedCount;                  // +1414
    blGuardedArray<bloo::blGraphNode*, 6> m_tracked; // +1418: the move points lit for the active goals
    blMutableArray<ZFEventManager::SEventRanking> m_rankings1430; // +1430
    blMutableArray<ZFEventManager::SEventRanking> m_rankings143C; // +143c
    blMutableArray<ZFEventManager::SGroupRanking> m_groupRankings; // +1448
    blMutableArray<ZFEventManager::SEventRanking> m_rankings1454; // +1454
    void (TodoHud::*m_apiCallback)(blEvent*);     // +1460: the multiplayer listener waited on
    void (TodoHud::*m_pendingPopulate)(blEvent*); // +1468: run when api data arrives
    void (TodoHud::*m_pendingLeaderboard)(blEvent*); // +1470: run when leaderboard data arrives
    int m_apiDone;                       // +1478
    int m_unknown147C;                   // +147c: 1 at start
    u32 m_leaderboard;                   // +1480: 3 at start
    int m_unknown1484;                   // +1484
    int m_unknown1488;                   // +1488
    int m_unknown148C;                   // +148c
    int m_unknown1490;                   // +1490
    int m_loading;                       // +1494: the loading text is shown
    int m_unknown1498;                   // +1498: 1 at start
    int m_unknown149C;                   // +149c: 1 at start
    int m_unknown14A0;                   // +14a0: 1 at start
    int m_unknown14A4;                   // +14a4: 1 at start
    int m_refreshFacebook;               // +14a8
    int m_refreshGamecenter;             // +14ac
    int m_globalTeams;                   // +14b0: the leaderboard shows teams, 1 at start
    blNetworkEvent m_refreshEvent;       // +14b4: the event the refresh is run with
    ZFMultiplayer::SGroup m_teamData;    // +14c4
    char m_unknown1868[0x28];            // +1868: the inviter
    char m_unknown1890[0x20];            // +1890: the invited group's name
    int m_unknown18B0;                   // +18b0
    int m_unknown18B4;                   // +18b4
    int m_unknown18B8;                   // +18b8: the invited group's data arrived
    int m_unknown18BC;                   // +18bc: the inviter's data arrived
};

CHECK_OFFSET(TodoHud, m_calls, 0x160);
CHECK_OFFSET(TodoHud, m_callCallback, 0x1f8);
CHECK_OFFSET(TodoHud, m_pCarousel, 0x248);
CHECK_OFFSET(TodoHud, m_activeGoal, 0x280);
CHECK_OFFSET(TodoHud, m_pActive, 0x2ec);
CHECK_OFFSET(TodoHud, m_activeElements, 0x30c);
CHECK_OFFSET(TodoHud, m_save, 0x348);
CHECK_OFFSET(TodoHud, m_pSelectedContact, 0x76c);
CHECK_OFFSET(TodoHud, m_contacts, 0x11b0);
CHECK_OFFSET(TodoHud, m_unknown7C8, 0x7c8);
CHECK_OFFSET(TodoHud, m_teamPlates, 0x870);
CHECK_OFFSET(TodoHud, m_unknownFA4, 0xfa4);
CHECK_OFFSET(TodoHud, m_panels, 0x1278);
CHECK_OFFSET(TodoHud, m_rankings1430, 0x1430);
CHECK_OFFSET(TodoHud, m_apiCallback, 0x1460);
CHECK_OFFSET(TodoHud, m_refreshEvent, 0x14b4);
CHECK_OFFSET(TodoHud, m_unknown1890, 0x1890);
CHECK_SIZE(TodoHud, 0x18c0); // at least
