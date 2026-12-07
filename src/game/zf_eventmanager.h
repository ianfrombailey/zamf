// the live event manager (zf_eventmanager.cpp): timed events downloaded with the app updater json, the player's
// progress in each, their rewards and rankings. only the members used so far, with their arm offsets.
#pragma once

#include "bl.h"

class blSceneObject;
class blLevelObject;
#include "bl_date.h"
#include "bl_hashtable.h"
#include "bl_mutablearray.h"
#include "bl_guardedarray.h"
#include "bloo/bl_event.h"
#include "bloo/bl_eventhandler.h"
#include "bloo/bl_singleton.h"
#include "libjson.h"
#include "bloo/bl_serializationmanager.h"

// the event raised when an enemy dies (6000) or loot is opened (0x1771).
class ZFEventCurrencyEvent : public blEvent {
public:
    ZFEventCurrencyEvent() {}
    // 0016d628
    ZFEventCurrencyEvent(u32 type, blGameObject* sender, void* object, f32 x, u32 source)
    {
        m_pSender = sender;
        m_type = type;
        pObject = object;
        unknown10 = x;
        this->source = source;
    }
    void* pObject; // 0x0c
    f32 unknown10; // 0x10: the drop's x
    u32 source;    // 0x14: the enemy or loot type hash
};

class ZFEventManager : public blSingleton<ZFEventManager>, public blEventHandler<10> {
public:
    // a reward handed out by an event (type hash, unused, amount). ARM size 0xc.
    struct SEventReward {
        u32 type;    // 0x0
        u32 item;    // 0x4: the item, currency or customization tag
        u32 amount;  // 0x8
    };

    // a score reward step (SEventCollectionReward in the original). ARM size 0xc.
    struct SProgressReward {
        u32 score;              // 0x0
        u32 rewardCount;        // 0x4
        SEventReward* pRewards; // 0x8: allocated by the json parser
    };
    typedef SProgressReward SEventCollectionReward;

    // a ranking tier's end rewards. ARM size 0x48.
    struct SEventRankingTier {
        u32 minRank; // 0x00
        u32 maxRank; // 0x04
        blGuardedArray<SEventReward, 5> rewards; // 0x08
        u32 rewardCount;                         // 0x44
    };

    // the reward items shown on the event hud. ARM size 0x14.
    struct SDisplayedItemData {
        u32 unknown0;
        blLevelObject* pLevelObject; // 0x04: an item's loot object
        blSceneObject* pObject;      // 0x08
        void* pCard;                 // 0x0c: deleted with the data
        u32 type;                    // 0x10: the reward type hash
    };

    // a chance to drop event currency from a source type ("any" matches all). ARM size 0x24.
    struct SLootDropChance {
        u32 min;                       // 0x00
        u32 max;                       // 0x04
        u32 chance;                    // 0x08: percent
        blGuardedArray<u32, 5> types;  // 0x0c
        u32 typeCount;                 // 0x20
    };


    // a team mate's score in an event. ARM size 0x30.
    struct STeamAllyData {
        char playerID[0x28]; // 0x00
        u32 collected;       // 0x28: the score already collected from
        u32 score;           // 0x2c
    };

    // a team ranking tier's rewards. ARM size 0x50.
    struct SEventTeamTier {
        u32 teamStartRank;   // 0x00
        u32 teamEndRank;     // 0x04
        u32 playerStartRank; // 0x08
        u32 playerEndRank;   // 0x0c
        blGuardedArray<SEventReward, 5> rewards; // 0x10
        u32 rewardCount;     // 0x4c
    };

    // the event's promo poster. ARM size 0x8c.
    struct SEventPromo {
        char image[0x80];           // 0x00
        u32 leadupMinutes;          // 0x80: shown as pending this long before the start
        u32 activeReminderPeriod;   // 0x84
        u32 inactiveReminderPeriod; // 0x88
    };

    // the event's currency and its drop tables. ARM size 0x930.
    struct SEventCurrency {
        u32 id;                                          // 0x000: identifier hash
        char name[0x20];                                 // 0x004
        u32 sprite;                                      // 0x024
        blGuardedArray<SLootDropChance, 32> enemyDrops;  // 0x028: on event 6000
        u32 enemyDropCount;                              // 0x4a8
        blGuardedArray<SLootDropChance, 32> lootDrops;   // 0x4ac: on event 0x1771 (scavenging)
        u32 lootDropCount;                               // 0x92c
    };

    // one downloaded event. ARM size 0x1300.
    struct SEvent {
        u32 unknown0;
        u32 id;                         // 0x004: the event_id string hashed
        char name[0x20];                // 0x008
        char description[0x80];         // 0x028
        u32 colour;                     // 0x0a8
        char smallIcon[0x20];           // 0x0ac
        char mediumIcon[0x20];          // 0x0cc
        char largeIcon[0x20];           // 0x0ec
        u32 minLevel;                   // 0x10c
        u32 maxLevel;                   // 0x110
        blDate start;                   // 0x114
        blDate end;                     // 0x120
        SEventPromo promo;              // 0x12c
        SEventCurrency currency;        // 0x1b8
        u32 unknownAE8;
        SProgressReward* pProgressRewards; // 0xaec
        u32 progressRewardCount;        // 0xaf0
        blGuardedArray<SEventRankingTier, 10> rankingTiers; // 0xaf4
        u32 rankingTierCount;           // 0xdc4
        blGuardedArray<SEventTeamTier, 10> teamTiers; // 0xdc8
        u32 teamTierCount;              // 0x10e8
        u32 episode;                    // 0x10ec: the episode name hash for an episode event, else 0
        char topRewardText[0x80];       // 0x10f0
        char bountyRewardText[0x80];    // 0x1170
        char teamRewardText[0x80];      // 0x11f0
        char hintText[0x80];            // 0x1270
        u32 startHours;                 // 0x12f0: added to the start date
        u32 teamRewardCap;              // 0x12f4
        f32 teamRewardFactor;           // 0x12f8
        u32 endHours;                   // 0x12fc: added to the end date
    };
    CHECK_OFFSET(SEvent, episode, 0x10ec);
    CHECK_OFFSET(SEvent, currency, 0x1b8);
    CHECK_OFFSET(SEvent, pProgressRewards, 0xaec);
    CHECK_SIZE(SEvent, 0x1300);

    // the player's progress in an event. ARM size 0x1fc.
    struct SPlayerEventState {
        u32 id;    // 0x0
        u32 state; // 0x4: above 2 once started, 4 when completed
        u32 tier;  // 0x8
        u32 score; // 0xc
        u32 lastShown; // 0x10: when the promo was last shown (seconds)
        blGuardedArray<STeamAllyData, 10> allies; // 0x14
        u32 allyCount; // 0x1f4
        u32 unknown1F8; // 0x1f8: set when the event ended with no score
    };
    CHECK_SIZE(SPlayerEventState, 0x1fc);

    // a player's place in an event's ranking. ARM size 0x54.
    struct SEventRanking {
        u32 eventID;        // 0x00
        char name[0x20];    // 0x04
        char playerID[0x28]; // 0x24
        u32 score;          // 0x4c
        u32 rank;           // 0x50: from 0
    };

    // a team's place in an event's ranking. ARM size 0x8c.
    struct SGroupRanking {
        u32 eventID;    // 0x00
        char name[0x80]; // 0x04: the group id
        u32 score;      // 0x84
        u32 rank;       // 0x88
    };

    ZFEventManager();
    ~ZFEventManager();
    void Init();
    void Update() override;

    bool IsAnEventActive();
    int CheckEventTriggerConditions(u32 id);
    int CheckMenuEventCardConditions(const SEvent* event, const SPlayerEventState* state);
    u32 CheckIfEventHUDPromoShouldDisplay();
    int CheckPromoTriggerConditions(const SEvent* event, const SPlayerEventState* state);
    void ResetPromoIfActive();
    int CheckForNewEventsToDisplay();
    void DisplayEventPosterByID(u32 id);
    void DisplayEventPosterByIndex(u32 index);
    void InProgressEvents();
    blErrorCode SerializeInEvent(const char* name, SEvent& event);
    void WipeData();
    blErrorCode UpdateEventState(u32 id, u32 state, int force);
    u32 GetEventByEpisodeName(u32 episode);
    blErrorCode SetActiveEvent(u32 id);
    blErrorCode RemoveActiveEvent(u32 id);
    blErrorCode StartEvent(u32 id);
    blErrorCode RegisterEvent(const SEvent& event);
    int OverWriteEvent(const SEvent& event);
    blErrorCode QuitEventEpisode(u32 id);
    void EvaluateEventCurrencyDrops(blEvent* event);
    void GenerateEventReward(const SEventReward* reward, void* object, f32 unknown);
    blErrorCode ParseEventDataJSON(JSONNODE* json, SEvent& event);
    blErrorCode CompleteEvent(u32 id);
    SEventRanking* GetPlayerRankingForEvent(u32 player, u32 id);
    u32 GetScoreForCollectionReward(u32 id, u32 index);
    const SProgressReward* GetProgressRewardsForScore(u32 id, u32 score);
    blErrorCode CollectedProgressRewardsForEvent(u32 id);
    blErrorCode CollectedEndRewardsForEvent(u32 id);
    blErrorCode UpdateLocalEventScore(u32 id, u32 score);
    void CompileRewardList(const SEventCollectionReward* reward);
    int CompileRewardList(const SEventRankingTier* tier);
    const SEventRankingTier* GetPlayerEventTier(u32 id);
    blSceneObject* GetFirstProgressRewardSceneObject(u32 index);
    blSceneObject* GetFirstCompletionRewardSceneObject(u32 tier, const SEvent* event);
    blSceneObject* RewardSceneObject(const SEventReward* reward);
    SEventRanking* GetCurrentEventRankingByEvent(u32 id);
    SEventRanking* GetCurrentEventRankingByPlayerID(const char* player);
    void SortCurrentEventRankings();
    SGroupRanking* GetGroupRankingForEvent(const char* group, u32 id);
    void AddRankingToRecentQueryList(const SEventRanking& ranking);
    void ClearRecentQueryList();
    blMutableArray<SEventRanking>* GetRecentRankingQueryList();
    void CachePlayerRank(const SEventRanking& ranking);
    void CacheGroupRank(const SGroupRanking& ranking);
    void AddGroupRankingToRecentQueryList(const SGroupRanking& ranking);
    void ClearRecentGroupQueryList();
    blMutableArray<SGroupRanking>* GetRecentGroupRankingQueryList();
    void UpdatePlayerEventRanking(const SEventRanking& ranking);
    STeamAllyData* GetMaximumCollectableTeamAllyData();
    void UpdateTeamAlly(u32 player, const SEventRanking& ranking);
    const SEventReward* GetTeamRewards(const SGroupRanking* ranking);
    void TriggerRewardPopup(u32 id, const SPlayerEventState* state, int progress, blSceneObject* object);
    u32 GetPlayerEventTierIndex(u32 id);
    SEvent* GetMostRecentEvent();
    void SendLocalEventScores();
    void ShowEventSummary(blEvent* event);
    void FinishEvent(blEvent* event);
    void ClaimPendingEventRewards(blEvent* event);
    void CleanDisplayedItemData(SDisplayedItemData* data);
    void CollectFromAlly(u32 player);
    blSceneObject* ItemCardHelper(blLevelObject* object, u32 customization);
    void Dummy(blEvent* event);
    void GiveUncollectedRewardsForBadEvent(u32 id);
    void GiveUncollectedRewardsForBadEventCallback(blEvent* event);
    u32 GetEventLength(const SEvent& event);
    bool HasEventStarted(const SEvent& event);
    int IsEventPending(const SEvent& event);
    int IsEventRunning(const SEvent& event);
    int IsEventOver(const SEvent& event);
    bool HasEventEnded(const SEvent& event);
    u32 EventTimeRemaining(const SEvent& event);
    u32 TimeUntilEvent(const SEvent& event);
    bool IsEventEpisode(const SEvent& event);
    int IsEventEpisode(u32 id);
    bool HasPlayerStartedEvent(u32 id);
    bool HasPlayerCompletedEvent(u32 id);
    const SProgressReward* GetPlayerEventProgressReward(u32 id);
    u32 GetPlayerEventProgressRewardIndex(u32 id);
    u32 GetActiveEventID();
    SEvent* GetEventByID(u32 id);
    int IsEventIDRegistered(u32 id);
    const SPlayerEventState* GetPlayerEventState(u32 id);
    SPlayerEventState* GetPlayerEventStateNonConst(u32 id);
    u32 GetCurrentEventTierByEventID(u32 id);
    u32 GetLocalEventScore(u32 id);
    u32 GetLocalEventRank(u32 id);
    static blErrorCode ParseScoreJSON(JSONNODE* json, SEventRanking* ranking);
    static blErrorCode ParseRewardJSON(JSONNODE* json, SEventReward* reward);
    static blErrorCode ParseSimpleRankingJSON(JSONNODE* json, SEventRanking* ranking);
    static blErrorCode ParseRankingJSON(JSONNODE* json, u32 id, SEventRanking* ranking);
    static blErrorCode ParseGroupRankingJSON(JSONNODE* json, u32 id, SGroupRanking* ranking);
    static blErrorCode ParseEventLootChanceJSON(JSONNODE* json, SLootDropChance* chance);
    static blErrorCode ParseEventRankingTierJSON(JSONNODE* json, SEventRankingTier* tier);
    static blErrorCode ParseEventCollectionRewardJSON(JSONNODE* json, SEventCollectionReward* reward);
    static blErrorCode ParseEventTeamTierJSON(JSONNODE* json, SEventTeamTier* tier);
    static blErrorCode ParseEventCurrencyJSON(JSONNODE* json, SEventCurrency* currency);
    static blErrorCode ParseEventPromoJSON(JSONNODE* json, SEventPromo* promo);
    SEvent* GetActiveEventData();
    void* GetDisplayedItemData();
    void SetEventRankTotal(u32 id, u32 total);
    u32 GetTotalRankings(u32 id);

    void PromoJSONAvailable(blEvent* event);
    void EventJSONAvailable(blEvent* event);
    void UnloadEventData(SEvent* event);
    blErrorCode SerializeInEventStateData();
    void SerializeOutEventStateData();
    void OnConflictingStateSaveData(blEvent* event);
    void OnConflictingEventSaveData(blEvent* event);
    void EventSaveDataV1ToV2(blSerializationEvent* event);
    void EventSaveDataV2ToV3(blSerializationEvent* event);
    void EventSaveDataV3ToV4(blSerializationEvent* event);
    void EventSaveDataV4ToV5(blSerializationEvent* event);

    // 00410f2c, 00410f30: set by this object's static init.
    static u32 kGameEventStateSectionName;
    static u32 kGameEventListSectionName;

    u32 m_completedEventID;                           // +108: the last event whose summary was shown
    u32 m_nextScoreSend;                              // +10c: seconds; scores are sent at most every 5
    u32 m_eventOverShown;                             // +110
    u32 m_eventCount;                                 // +114
    blGuardedArray<SEvent, 16> m_events;              // +118
    u32 m_playerStateCount;                           // +13118
    blGuardedArray<SPlayerEventState, 16> m_playerStates; // +1311c
    blMutableArray<SEventRanking> m_currentRankings;        // +150dc
    blMutableArray<SEventRanking> m_recentQueryList;        // +150e8
    blMutableArray<SGroupRanking> m_recentGroupQueryList;   // +150f4
    blMutableArray<SEventRanking> m_cachedRanks;   // +15100
    blMutableArray<SGroupRanking> m_cachedGroupRanks; // +1510c
    blMutableArray<const SEventReward*> m_rewards;    // +15118
    blHashTable<u32, 4>* m_pRankTotals;               // +15124: event id to its ranking count
    SEventRanking m_lastSentRanking;                  // +15128
    u32 m_lastScoreSendTime;                          // +1517c
    SEvent* m_pActiveEvent;                           // +15180
    SDisplayedItemData m_displayedItemData;           // +15184
    SDisplayedItemData m_shownItemData;               // +15198
    u32 m_rewardPopupPending;                         // +151ac
    u32 m_lastBadEventQuery;                          // +151b0: ms
    void CreateEventLocalNotifications(); // 002f1330, declared by sub run 14
    // 002fa7c0: the last sent score, while its event is the active one.
    u32 GetLastScore() { return m_lastSentRanking.eventID == GetActiveEventID() ? m_lastSentRanking.score : 0; }
    // 002fa7fc
    u32 GetLastScoreTimeStamp() { return m_lastScoreSendTime; }
};
