// the live event manager.
#include "zf_eventmanager.h"

#include "Decomp.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_notifications.h"
#include "bloo/bl_networkmanager.h"
#include "libjson.h"
#include <stdlib.h>
#include <stdio.h>
#include "bl_random.h"
#include "bl_colour.h"
#include "bl_commandbuffer.h"
#include "loot_manager.h"
#include "item_components.h"
#include "object_factory.h"
#include "global.h"
#include "card_factory.h"
#include "bloo/bl_soundmanager.h"
#include "zf_multiplayer.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_levelobject.h"
#include "state_mainmenu.h"
#include "pet.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "bloo/bl_timer.h"
#include "state_summary_event.h"
#include "bl_teammanager.h"
#include "zamf_utilities.h"
#include "customization_manager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_sceneobject.h"
#include <string.h>
#include "bl_web.h"
#include "global.h"
#include "episode_manager.h"
#include "character_base.h"
#include "decorator_player.h"
#include "event_hud.h"
#include "state_event.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_statemanager.h"
#include "bloo/bl_tweener.h"
#include "bl_file.h"
#include "bl_filemgr.h"
#include "bl_resourcemgr.h"
#include "default_hud.h"
#include "todo_hud.h"
#include "enemy_hud.h"
#include "promo_hud.h"
#include "zf_promo_manager.h"
#include "bloo/bl_app.h"
#include "zombie_game.h"

const char* BLOOReplacementStringLookupFunc(void* context, const char* name);

// the event the network manager raises once the app updater json is in (invented name).
static const u32 kBlEventAppUpdaterJSON = 0x195;

u32 ZFEventManager::kGameEventStateSectionName = BlHash("event_state_serialization"); // 00410f2c
u32 ZFEventManager::kGameEventListSectionName = BlHash("event_List_serialization"); // 00410f30

// an event's start and end in seconds, each date moved by its hours.
static u32 L_EventStart(const ZFEventManager::SEvent& event)
{
    return (u32)BlDate_ToSecondsFromReferenceDate(event.start) + event.startHours * 3600;
}

static u32 L_EventEnd(const ZFEventManager::SEvent& event)
{
    return (u32)BlDate_ToSecondsFromReferenceDate(event.end) + event.endHours * 3600;
}



// 002ebb50
ZFEventManager::ZFEventManager()
{
    m_completedEventID = 0;
    m_pRankTotals = nullptr;
    m_lastScoreSendTime = 0;
    m_pActiveEvent = nullptr;
    m_rewardPopupPending = 0;
    m_lastBadEventQuery = 0;
    BlMemZero(&m_displayedItemData, sizeof(m_displayedItemData));
    BlMemZero(&m_shownItemData, sizeof(m_shownItemData));
    for (u32 i = 0; i < 16; i++) {
        BlMemZero(&m_events[i], sizeof(SEvent));
        BlMemZero(&m_playerStates[i], sizeof(SPlayerEventState));
    }
    m_pRankTotals = new blHashTable<u32, 4>(0x20);
    m_nextScoreSend = 0;
}

// 002ebd44
ZFEventManager::~ZFEventManager()
{
    for (u32 i = 0; i < m_eventCount; i++)
        UnloadEventData(&m_events[i]);
    blSingleton<blNetworkManager>::Instance()->RemoveEventCallback(kBlEventAppUpdaterJSON, this,
        &ZFEventManager::EventJSONAvailable);
    m_pActiveEvent = nullptr;
    m_eventCount = 0;
    m_playerStateCount = 0;
    if (m_pRankTotals != nullptr) {
        delete m_pRankTotals;
        m_pRankTotals = nullptr;
    }
}

// 002ebf04: loads the saved progress, then waits for the updater json (or reads it now).
void ZFEventManager::Init()
{
    m_pActiveEvent = nullptr;
    m_eventCount = 0;
    m_playerStateCount = 0;
    m_eventOverShown = 0;
    SerializeInEventStateData();
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->AddEventCallback(kBlEventAppUpdaterJSON, this, &ZFEventManager::EventJSONAvailable, nullptr);
    network->AddEventCallback(kBlEventAppUpdaterJSON, this, &ZFEventManager::PromoJSONAvailable, nullptr);
    if (network->IsAppUpdaterJSONAvailable()) {
        EventJSONAvailable(nullptr);
        PromoJSONAvailable(nullptr);
        JSONNODE* json = network->GetAppUpdaterJSON();
        if (json != nullptr)
            json_delete(json);
    }
}

// 002ebff8
void ZFEventManager::Update()
{
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 badEvent = BlWeb_RemoteConstUIntVal(web, BlHash("retro_give_rewards_eventid"), 0);
    if (badEvent != 0)
        GiveUncollectedRewardsForBadEvent(badEvent);
    EventHud* hud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    u32 promo = CheckIfEventHUDPromoShouldDisplay();
    if (promo != 0xffffffff && !hud->IsPromoVisible() && m_pActiveEvent == nullptr) {
        SEvent* event = GetEventByID(m_playerStates[promo].id);
        if (event != nullptr) {
            blSingleton<EventState>::Instance()->SetIsPreviewEvent(!IsEventRunning(*event) && IsEventPending(*event));
            hud->Show();
            hud->ShowEventPromo(m_playerStates[promo].id);
        }
    }
    // no null check on the hud here (as in the original).
    if (m_pActiveEvent != nullptr)
        hud->Show();
    // the first started event that is over gets completed.
    for (u32 i = 0; i < m_eventCount; i++) {
        SEvent& event = m_events[i];
        const SPlayerEventState* state = GetPlayerEventState(event.id);
        if (state != nullptr && state->state != 5 && IsEventOver(event)) {
            CompleteEvent(event.id);
            return;
        }
    }
}

// 002ec1dc
bool ZFEventManager::IsAnEventActive()
{
    return m_pActiveEvent != nullptr;
}

// 002ec1f4: the event is an episode event for the current episode.
int ZFEventManager::CheckEventTriggerConditions(u32 id)
{
    u32 episode = BlHash(blSingleton<EpisodeManager>::Instance()->GetEpisodeName());
    SEvent* event = GetEventByID(id);
    if (event == nullptr)
        return 0;
    if (!IsEventEpisode(*event) || event->episode != episode)
        return 0;
    return 1;
}

// 002ec270: the player's level is in the event's range and the event is offered, joined or started (1 to 3).
int ZFEventManager::CheckMenuEventCardConditions(const SEvent* event, const SPlayerEventState* state)
{
    if (event == nullptr)
        return 0;
    if (state == nullptr)
        return 0;
    CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    u32 level = character->GetAttributeValue(ICharacter::kAttributeLevel);
    bool levelOk = !(level < event->minLevel || event->maxLevel < level);
    bool stateOk = state->state == 1 || state->state == 2 || state->state == 3;
    if (levelOk && stateOk)
        return 1;
    return 0;
}

// 002ec318: in level range, offered (state 1), and running or pending.
int ZFEventManager::CheckPromoTriggerConditions(const SEvent* event, const SPlayerEventState* state)
{
    if (event == nullptr)
        return 0;
    if (state == nullptr)
        return 0;
    CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    u32 level = character->GetAttributeValue(ICharacter::kAttributeLevel);
    bool levelOk = !(level < event->minLevel || event->maxLevel < level);
    u32 status = state->state;
    bool live = IsEventRunning(*event) || IsEventPending(*event);
    if (levelOk && status == 1 && live)
        return 1;
    return 0;
}

// 002ec3d8
void ZFEventManager::ResetPromoIfActive()
{
    for (u32 i = 0; i < m_playerStateCount; i++) {
        SPlayerEventState* state = &m_playerStates[i];
        SEvent* event = GetEventByID(state->id);
        if (event != nullptr && IsEventRunning(*event))
            state->lastShown = 0;
    }
}

// 002ec578: events the player's level allows that are new or not shown for a day.
int ZFEventManager::CheckForNewEventsToDisplay()
{
    int count = 0;
    CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    u32 level = character->GetAttributeValue(ICharacter::kAttributeLevel);
    for (u32 i = 0; i < m_playerStateCount; i++) {
        SPlayerEventState* state = &m_playerStates[i];
        SEvent* event = GetEventByID(state->id);
        u32 now = (u32)BlSecondsSinceReferenceDate(0);
        if (event->minLevel <= level && (state->state == 1 || now - state->lastShown > 86400))
            count++;
    }
    return count;
}

// 002ec650: marks the event seen (1 before the start, 2 after), then fades to the event state.
void ZFEventManager::DisplayEventPosterByID(u32 id)
{
    EventState* state = blSingleton<EventState>::Instance();
    SEvent* event = GetEventByID(id);
    if (GetPlayerEventState(id)->state < 3 && HasEventStarted(*event)) {
        if (!HasEventStarted(*event))
            UpdateEventState(id, 1, 0);
        else
            UpdateEventState(id, 2, 0);
    }
    L_SlideHudsOut();
    state->SetEvent(id);
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 250, static_cast<blTweener::ETweenProgress_Style>(0));
    tween = tween->TweenFade(1.0f);
    tween->WithCallback(blStateManager::PushTransitionCallback, state);
}

// 002ec754
void ZFEventManager::DisplayEventPosterByIndex(u32 index)
{
    if (index < m_playerStateCount)
        DisplayEventPosterByID(m_playerStates[index].id);
    else
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Nope",
            "D_ Trying to display event poster for a given index, except it's not a valid index.");
}

// 002ec7b8: resumes the started (3) event of the current episode.
void ZFEventManager::InProgressEvents()
{
    u32 episode = BlHash(blSingleton<EpisodeManager>::Instance()->GetEpisodeName());
    for (u32 i = 0; i < m_playerStateCount; i++) {
        const SPlayerEventState* state = GetPlayerEventState(m_playerStates[i].id);
        u32 id = m_playerStates[i].id;
        bool here = IsEventEpisode(id) && GetEventByEpisodeName(episode) == id;
        if (state->state == 3 && here) {
            SetActiveEvent(state->id);
            return;
        }
    }
}

// 002ec88c: the event file is copied out of the pack and parsed (the json is not freed, as in the original).
blErrorCode ZFEventManager::SerializeInEvent(const char* name, SEvent& event)
{
    char path[0x204];
    u8 text[0x4000];
    BlFileMgr_GetTempPath(path, sizeof(path), nullptr);
    BlStrCat(path, "/", sizeof(path));
    BlStrCat(path, name, sizeof(path));
    BlResourceMgr_CopyFromFileFromPack(name, path);
    BlMemZero(text, sizeof(text));
    void* file = BlFile_Open(path, static_cast<blFileOpenMode>(1));
    if (file == nullptr)
        return static_cast<blErrorCode>(10);
    BlFile_Read(file, text, BlFile_GetSize(path));
    BlFile_Close(file);
    JSONNODE* json = json_parse((const char*)text);
    if (ParseEventDataJSON(json, event) != 0)
        return static_cast<blErrorCode>(12);
    return kBlErrorSuccess;
}

// 002ec994
void ZFEventManager::WipeData()
{
    for (u32 i = 0; i < m_eventCount; i++)
        UnloadEventData(&m_events[i]);
    m_pActiveEvent = nullptr;
    m_eventCount = 0;
    m_playerStateCount = 0;
    BlMemZero(&m_events, sizeof(m_events));
    BlMemZero(&m_playerStates, sizeof(m_playerStates));
}

// 002ed900
u32 ZFEventManager::GetEventLength(const SEvent& event)
{
    return BlDate_NumberOfDaysBetween(event.start, event.end);
}

// 002ed92c
bool ZFEventManager::HasEventStarted(const SEvent& event)
{
    u32 now = (u32)BlSecondsSinceReferenceDate(0);
    u32 start = L_EventStart(event);
    L_EventEnd(event);
    return start <= now;
}

// 002ed9e0: pending from pendingMinutes before the start until the end.
int ZFEventManager::IsEventPending(const SEvent& event)
{
    u32 now = (u32)BlSecondsSinceReferenceDate(0);
    u32 start = L_EventStart(event);
    u32 end = L_EventEnd(event);
    if (now < start) {
        if (start - event.promo.leadupMinutes * 60 < now)
            return 1;
    } else if (now < end) {
        return 1;
    }
    return 0;
}

// 002edab8
int ZFEventManager::IsEventRunning(const SEvent& event)
{
    u32 now = (u32)BlSecondsSinceReferenceDate(0);
    u32 start = L_EventStart(event);
    u32 end = L_EventEnd(event);
    if (now < start)
        return 0;
    if (now < end)
        return 1;
    return 0;
}

// 002edb78
int ZFEventManager::IsEventOver(const SEvent& event)
{
    if (!HasEventEnded(event) || !HasEventStarted(event))
        return 0;
    return 1;
}

// 002edbac
bool ZFEventManager::HasEventEnded(const SEvent& event)
{
    u32 now = (u32)BlSecondsSinceReferenceDate(0);
    L_EventStart(event);
    u32 end = L_EventEnd(event);
    return end <= now;
}

// 002edc60
u32 ZFEventManager::EventTimeRemaining(const SEvent& event)
{
    if (HasEventEnded(event))
        return 0;
    u32 now = (u32)BlSecondsSinceReferenceDate(0);
    L_EventStart(event);
    u32 end = L_EventEnd(event);
    if (end < now)
        return 0;
    return end - now;
}

// 002edd38
u32 ZFEventManager::TimeUntilEvent(const SEvent& event)
{
    if (HasEventStarted(event))
        return 0;
    u32 now = (u32)BlSecondsSinceReferenceDate(0);
    u32 start = L_EventStart(event);
    L_EventEnd(event);
    if (now < start)
        return start - now;
    return 0;
}

// 002ede10
bool ZFEventManager::IsEventEpisode(const SEvent& event)
{
    return event.episode != 0;
}

// 002ede2c
int ZFEventManager::IsEventEpisode(u32 id)
{
    SEvent* event = GetEventByID(id);
    if (event == nullptr)
        return 0;
    return IsEventEpisode(*event);
}

// 002ede64
bool ZFEventManager::HasPlayerStartedEvent(u32 id)
{
    const SPlayerEventState* state = GetPlayerEventState(id);
    if (state == nullptr)
        return false;
    return state->state > 2;
}

// 002ede98: no null check (as in the original).
bool ZFEventManager::HasPlayerCompletedEvent(u32 id)
{
    return GetPlayerEventState(id)->state == 4;
}

// 002edec0
const ZFEventManager::SProgressReward* ZFEventManager::GetPlayerEventProgressReward(u32 id)
{
    u32 index = GetPlayerEventProgressRewardIndex(id);
    return &GetEventByID(id)->pProgressRewards[index];
}

// 002edf08: the first step the score has not passed; past them all, rankingTierCount - 1.
u32 ZFEventManager::GetPlayerEventProgressRewardIndex(u32 id)
{
    const SPlayerEventState* state = GetPlayerEventState(id);
    SEvent* event = GetEventByID(id);
    for (u32 i = 0; i < event->progressRewardCount; i++) {
        if (state->score <= event->pProgressRewards[i].score)
            return i;
    }
    return event->rankingTierCount - 1;
}

// 002eef48
u32 ZFEventManager::GetActiveEventID()
{
    if (m_pActiveEvent == nullptr)
        return 0;
    return m_pActiveEvent->id;
}

// 002ef018
ZFEventManager::SEvent* ZFEventManager::GetEventByID(u32 id)
{
    for (u32 i = 0; i < m_eventCount; i++) {
        if (m_events[i].id == id)
            return &m_events[i];
    }
    return nullptr;
}

// 002ef084
int ZFEventManager::IsEventIDRegistered(u32 id)
{
    for (u32 i = 0; i < m_eventCount; i++) {
        if (m_events[i].id == id)
            return 1;
    }
    return 0;
}

// 002ef1a0
const ZFEventManager::SPlayerEventState* ZFEventManager::GetPlayerEventState(u32 id)
{
    return GetPlayerEventStateNonConst(id);
}

// 002ef1bc
ZFEventManager::SPlayerEventState* ZFEventManager::GetPlayerEventStateNonConst(u32 id)
{
    for (u32 i = 0; i < m_playerStateCount; i++) {
        if (m_playerStates[i].id == id)
            return &m_playerStates[i];
    }
    return nullptr;
}

// 002ef388: 13 when the player has no state for the event.
u32 ZFEventManager::GetCurrentEventTierByEventID(u32 id)
{
    SPlayerEventState* state = GetPlayerEventStateNonConst(id);
    if (state == nullptr)
        return 13;
    return state->tier;
}

// 002ef6b4
u32 ZFEventManager::GetLocalEventScore(u32 id)
{
    SPlayerEventState* state = GetPlayerEventStateNonConst(id);
    if (state == nullptr)
        return 0;
    return state->score;
}

// 002ef7ec
ZFEventManager::SEvent* ZFEventManager::GetActiveEventData()
{
    return m_pActiveEvent;
}

// 002f0cb0
void* ZFEventManager::GetDisplayedItemData()
{
    return &m_displayedItemData;
}

// 002f11c0
void ZFEventManager::SetEventRankTotal(u32 id, u32 total)
{
    m_pRankTotals->SetItem(id, total);
}

// 002f11e8
u32 ZFEventManager::GetTotalRankings(u32 id)
{
    u32* total = m_pRankTotals->GetItem(id);
    if (total == nullptr)
        return 0;
    return *total;
}

// 002ed728
void ZFEventManager::PromoJSONAvailable(blEvent* event)
{
    char message[0x80];
    JSONNODE* promos = json_get(blSingleton<blNetworkManager>::Instance()->GetAppUpdaterJSON(), "promo_data");
    if (promos == nullptr)
        return;
    blErrorCode error = blSingleton<PromoManager>::Instance()->LoadPromosFromJSON(promos);
    if (error != 0) {
        BlStrPrintf(__FILE__, __LINE__, message, sizeof(message), "D_ Couldn't process Promo JSON: %s",
            BlGetErrorDesc(error));
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Event JSON Invalid", message);
    }
}

// 002ed7f4: the event in the updater json is parsed into a local and registered.
void ZFEventManager::EventJSONAvailable(blEvent* event)
{
    static SEvent s_parsed; // a stack local in the original (0x1300 bytes)
    char message[0x80];
    JSONNODE* json = blSingleton<blNetworkManager>::Instance()->GetAppUpdaterJSON();
    if (json_get(json, "event") == nullptr || json == nullptr)
        return;
    blErrorCode error = ParseEventDataJSON(blSingleton<blNetworkManager>::Instance()->GetAppUpdaterJSON(), s_parsed);
    if (error == 0) {
        RegisterEvent(s_parsed);
        return;
    }
    BlMemZero(message, sizeof(message));
    BlStrPrintf(__FILE__, __LINE__, message, sizeof(message), "D_ Couldn't process app JSON: %s", BlGetErrorDesc(error));
    blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Event JSON Invalid", message);
}

// 002efb04
void ZFEventManager::UnloadEventData(SEvent* event)
{
    if (event == nullptr)
        return;
    for (u32 i = 0; i < event->progressRewardCount; i++) {
        if (event->pProgressRewards[i].pRewards != nullptr && event->pProgressRewards[i].pRewards != nullptr)
            free(event->pProgressRewards[i].pRewards);
    }
    if (event->pProgressRewards != nullptr && event->pProgressRewards != nullptr)
        free(event->pProgressRewards);
    BlMemZero(event, sizeof(SEvent));
}

// 002eca2c: the player states, then the event list (its reward pointers are cleared: they are reloaded).
blErrorCode ZFEventManager::SerializeInEventStateData()
{
    blSerializationManager* serialization = blSingleton<blSerializationManager>::Instance();
    if (serialization->GetLastMinuteDataSize(kGameEventStateSectionName) != 0) {
        m_playerStateCount = 0;
        u32 size = serialization->GetLastMinuteDataSize(kGameEventStateSectionName);
        u8* data = (u8*)malloc(size);
        if (serialization->GetLastMinuteData(kGameEventStateSectionName, 1, data, this,
                &ZFEventManager::OnConflictingStateSaveData) == 0) {
            if (data != nullptr)
                free(data);
            return static_cast<blErrorCode>(12);
        }
        BlMemCpy(&m_playerStates, data, 0x1fc0);
        for (u32 i = 0; i < 16 && m_playerStates[i].id != 0; i++)
            m_playerStateCount++;
        if (data != nullptr)
            free(data);
    }
    if (serialization->GetLastMinuteDataSize(kGameEventListSectionName) != 0) {
        m_eventCount = 0;
        serialization->GetLastMinuteDataSize(kGameEventListSectionName);
        u8* data = (u8*)malloc(sizeof(m_events));
        if (serialization->GetLastMinuteData(kGameEventListSectionName, 5, data, this,
                &ZFEventManager::OnConflictingEventSaveData) == 0) {
            if (data != nullptr)
                free(data);
            return static_cast<blErrorCode>(12);
        }
        serialization->GetLastMinuteDataSize(kGameEventListSectionName);
        BlMemCpy(&m_events, data, sizeof(m_events));
        for (u32 i = 0; i < 16 && m_events[i].id != 0; i++) {
            m_events[i].progressRewardCount = 0;
            m_events[i].pProgressRewards = nullptr;
            m_eventCount++;
        }
        if (data != nullptr)
            free(data);
    }
    return kBlErrorSuccess;
}

// 002ecd18
void ZFEventManager::SerializeOutEventStateData()
{
    blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(kGameEventStateSectionName, 1, 0x1fc0,
        (const u8*)&m_playerStates);
    blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(kGameEventListSectionName, 5, sizeof(m_events),
        (const u8*)&m_events);
}

// 002ecdd8
void ZFEventManager::OnConflictingStateSaveData(blEvent* event)
{
}

// 002ecde4: older event lists are converted one step at a time (V4 to V5 is not called here).
void ZFEventManager::OnConflictingEventSaveData(blEvent* event)
{
    EventSaveDataV1ToV2(static_cast<blSerializationEvent*>(event));
    EventSaveDataV2ToV3(static_cast<blSerializationEvent*>(event));
    EventSaveDataV3ToV4(static_cast<blSerializationEvent*>(event));
}




// 002ec458
u32 ZFEventManager::CheckIfEventHUDPromoShouldDisplay()
{
    for (u32 i = 0; i < m_playerStateCount; i++) {
        SPlayerEventState* state = &m_playerStates[i];
        SEvent* event = GetEventByID(state->id);
        if (event == nullptr)
            continue;
        // the time and the running/pending checks are made and dropped (as in the original).
        (void)(u32)BlSecondsSinceReferenceDate(0);
        if (!IsEventRunning(*event))
            IsEventPending(*event);
        if (CheckPromoTriggerConditions(event, state))
            return i;
        if (state->state == 2)
            return i;
        if (state->state == 3 && m_pActiveEvent != event)
            return i;
    }
    return 0xffffffff;
}

// fills a popup from three string keys (the original repeats this per popup).
static void L_FillPopup(blPopup::PopUpInformation& info, const char* title, const char* body, const char* button)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    BlStrCpy(info.title, strings->GetString(BlHash(title)), sizeof(info.title));
    BlStrCpy(info.text, strings->GetString(BlHash(body)), sizeof(info.text));
    BlStrCpy(info.option1Text, strings->GetString(BlHash(button)), sizeof(info.option1Text));
}

// 002ee4a0: offered or seen events (1, 2) end unplayed (5); a started one (3) becomes completed (4) and, like a
// completed one, shows its summary: with a ranking and a score the summary, with a ranking and no score "event
// over", without a ranking the scores are sent and "event over" shows once for the active event.
blErrorCode ZFEventManager::CompleteEvent(u32 id)
{
    const SPlayerEventState* state = GetPlayerEventState(id);
    if (state == nullptr)
        return static_cast<blErrorCode>(11);
    SEvent* event = GetEventByID(id);
    if (event == nullptr)
        return static_cast<blErrorCode>(11);
    switch (state->state) {
    case 1:
    case 2:
        UpdateEventState(id, 5, 0);
        break;
    case 3:
        UpdateEventState(id, 4, 0);
        // fall through
    case 4: {
        u32 player = BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
        SEventRanking* ranking = GetPlayerRankingForEvent(player, id);
        const SPlayerEventState* current = GetPlayerEventState(id);
        blStringManager* strings = blSingleton<blStringManager>::Instance();
        const char* name = strings->GetLocalizedString(event->name, 0x80);
        strings->RemoveString(BlHash("event_name"));
        strings->AddString(BlHash("event_name"), name, 0);
        if (m_completedEventID == id)
            break;
        blPopup::PopUpInformation info;
        info.type = static_cast<blPopup::EPopUpType>(0);
        if (ranking != nullptr) {
            if (current->score != 0) {
                m_completedEventID = id;
                L_FillPopup(info, "event_complete_title", "event_complete_body", "event_complete_button");
                u32 rank = ranking->rank + 1;
                LogPlayerStatsEvent("Event_Ended", "EventName", static_cast<BlFlurryValType>(0), name, "FinalScore",
                    static_cast<BlFlurryValType>(1), &current->score, "FinalRank", static_cast<BlFlurryValType>(1),
                    &rank);
                blSingleton<SummaryStateEvent>::Instance()->SetEventID(event->id);
                blPopup::SetOption1Callback(&info, this, &ZFEventManager::ShowEventSummary, nullptr);
                blPopup::SetCloseCallback(&info, this, &ZFEventManager::ShowEventSummary, nullptr);
                blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0), &info);
                m_nextScoreSend = 0;
            } else {
                L_FillPopup(info, "event_over_popup_title", "event_over_popup_body", "event_over_button");
                blSingleton<SummaryStateEvent>::Instance()->SetEventID(event->id);
                GetPlayerEventStateNonConst(state->id)->unknown1F8 = 1;
                UpdateEventState(state->id, 5, 1);
                blPopup::SetOption1Callback(&info, this, &ZFEventManager::FinishEvent, nullptr);
                blPopup::SetCloseCallback(&info, this, &ZFEventManager::FinishEvent, nullptr);
                blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0), &info);
                m_nextScoreSend = 0;
            }
        } else {
            if (BlSecondsSinceReferenceDate(0) > (f64)m_nextScoreSend) {
                m_nextScoreSend = (u32)(BlSecondsSinceReferenceDate(0) + 5.0);
                SendLocalEventScores();
            }
            if (m_pActiveEvent != nullptr && m_pActiveEvent->id == id && m_eventOverShown == 0) {
                m_eventOverShown = 1;
                L_FillPopup(info, "event_over_popup_title", "event_over_popup_body", "event_over_button");
                blSingleton<SummaryStateEvent>::Instance()->SetEventID(event->id);
                blPopup::SetOption1Callback(&info, this, &ZFEventManager::FinishEvent, nullptr);
                blPopup::SetCloseCallback(&info, this, &ZFEventManager::FinishEvent, nullptr);
                blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0), &info);
            }
        }
        break;
    }
    default:
        UpdateEventState(id, 0, 0);
        break;
    }
    EventHud* hud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    hud->SlideOut();
    hud->Hide();
    return kBlErrorSuccess;
}

// 002f19c8: in the queried rankings, by player id hash.
ZFEventManager::SEventRanking* ZFEventManager::GetPlayerRankingForEvent(u32 player, u32 id)
{
    for (u32 i = 0; i < m_cachedRanks.GetNumItems(); i++) {
        SEventRanking* ranking = &m_cachedRanks[i];
        if (BlHash(ranking->playerID) == player && ranking->eventID == id)
            return ranking;
    }
    return nullptr;
}

// 002ef800: running events send the local score (0 on a jailbroken device), ended ones ask for the final rank.
void ZFEventManager::SendLocalEventScores()
{
    if (!ZombieGame::InGameplayState() || m_eventCount == 0)
        return;
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    const char* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
    blMutableArray<SEventRanking> scores;
    SEventRanking active;
    BlMemZero(&active, sizeof(active));
    for (u32 i = 0; i < m_playerStateCount; i++) {
        SEventRanking ranking;
        BlMemZero(&ranking, sizeof(ranking));
        ranking.eventID = m_playerStates[i].id;
        ranking.score = m_playerStates[i].score;
        SEvent* event = GetEventByID(ranking.eventID);
        if (event == nullptr)
            continue;
        if (!HasEventEnded(*event)) {
            if (BlDeviceIsJailbroken())
                ranking.score = 0;
            BlStrCpy(ranking.name, "", sizeof(ranking.name));
            BlStrCpy(ranking.playerID, player, sizeof(ranking.playerID));
            if (GetActiveEventID() == ranking.eventID)
                memcpy(&active, &ranking, sizeof(ranking));
            scores.PushBack(ranking);
        } else {
            char id[0x20];
            BlStrPrintf(__FILE__, __LINE__, id, sizeof(id), "%u", ranking.eventID);
            multiplayer->GetEventRankForPlayer(player, id);
        }
    }
    multiplayer->SendEventScoresForPlayer(player, scores, DPlayer::GetTeam());
    m_lastScoreSendTime = (u32)BlSecondsSinceReferenceDate(0);
    if (GetActiveEventID() == active.eventID)
        memcpy(&m_lastSentRanking, &active, sizeof(active));
    scores.RemoveAllItems();
}

// 002efc8c: waits (500 ms steps) until no chat, combat, scene change or full screen ui, then fades to the summary.
void ZFEventManager::ShowEventSummary(blEvent* event)
{
    bool busy = true;
    if (!blSingleton<zfChatController>::Instance()->IsActive(0) && !blSingleton<zfCombatController>::Instance()->IsActive() &&
        !blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() &&
        !blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI()) {
        GetApp();
        if (ZombieGame::InGameplayState())
            busy = false;
    }
    if (busy) {
        blSingleton<blTimer>::Instance()->AddDelay(500, this, &ZFEventManager::ShowEventSummary, nullptr, 0);
        return;
    }
    SummaryStateEvent* summary = blSingleton<SummaryStateEvent>::Instance();
    if (GetPlayerEventState(summary->GetEventID())->state == 5)
        return;
    Pet* pet = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet();
    if (pet != nullptr)
        pet->HideChatBubble();
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(0);
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->SlideHudOut();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideOut();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideOut();
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    blSingleton<SummaryStateEvent>::Instance()->SetCharacter(blSingleton<EpisodeManager>::Instance()->GetPlayer());
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 250, static_cast<blTweener::ETweenProgress_Style>(0));
    tween = tween->TweenFade(1.0f);
    tween->WithCallback(blStateManager::PushTransitionCallback, summary);
}

// 002efeb8: an episode event quits its episode (back to the main menu on its episodes page).
void ZFEventManager::FinishEvent(blEvent* event)
{
    m_eventOverShown = 0;
    if (m_pActiveEvent != nullptr && m_pActiveEvent->episode != 0) {
        blGameState* state = blSingleton<EpisodeManager>::Instance()->QuitCurrentEpisode(0);
        blSingleton<blStateManager>::Instance()->Clear();
        blSingleton<blStateManager>::Instance()->PushState(state);
        blGameState* menu = blSingleton<MainMenuState>::Instance();
        if (menu == state)
            blSingleton<MainMenuState>::Instance()->SetToStartOnEpisodes();
    }
    m_pActiveEvent = nullptr;
    blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud)->Hide();
}

// 002f3878: for a remotely flagged event whose end rewards were not collected, asks for the player's final rank
// (at most every 15 s); the answer comes back as event 0x1b58.
void ZFEventManager::GiveUncollectedRewardsForBadEvent(u32 id)
{
    char text[0x80];
    SEvent* event = GetEventByID(id);
    if (event == nullptr)
        return;
    u32 now = BlGetTimeInMs(0);
    u32 last = m_lastBadEventQuery;
    const SPlayerEventState* state = GetPlayerEventState(id);
    if (state == nullptr || state->unknown1F8 != 0 || now - last < 15000)
        return;
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", event->id);
    AddEventCallback(0x1b58, this, &ZFEventManager::GiveUncollectedRewardsForBadEventCallback, (void*)(uintptr_t)id);
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    multiplayer->GetEventRankForPlayer(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID(), text);
    m_lastBadEventQuery = BlGetTimeInMs(0);
}

// 002f3380: the final rank came back. Events with tiers show their summary; the two early events (no tiers) give
// a fixed item by rank (1-100, 101-1000, 1001-10000). The event is read before the null check (as in the original).
void ZFEventManager::GiveUncollectedRewardsForBadEventCallback(blEvent* event)
{
    u32 id = (u32)(uintptr_t)event->m_pUserData;
    SEvent* data = GetEventByID(id);
    if (event == nullptr) {
        RemoveEventCallback(0x1b58, this, &ZFEventManager::GiveUncollectedRewardsForBadEventCallback);
        return;
    }
    u32 items[3] = {0, 0, 0};
    f32 ranks[6] = {0, 0, 0, 0, 0, 0};
    u32 reward = 0;
    auto setRewards = [&](const char* top, const char* middle, const char* bottom) {
        items[0] = BlHash(top);
        items[1] = BlHash(middle);
        items[2] = BlHash(bottom);
        ranks[0] = 1.0f;
        ranks[1] = 100.0f;
        ranks[2] = 101.0f;
        ranks[3] = 1000.0f;
        ranks[4] = 1001.0f;
        ranks[5] = 10000.0f;
    };
    if (data->id == 0xaa77597)
        setRewards("event1_battleaxe2", "event1_gasmask1", "event1_tigergloves1");
    else if (data->id == BlHash("night_event_sept2013"))
        setRewards("event2_beargun1", "event2_spikehammer1", "event2_nunchucks1");
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    DPlayer* player = episodes->GetPlayer();
    SPlayerEventState* state = GetPlayerEventStateNonConst(data->id);
    if (state != nullptr) {
        u32 tier = GetPlayerEventTierIndex(data->id);
        if (state->unknown1F8 == 0) {
            if (data->rankingTierCount != 0 && data->rankingTierCount == tier) {
                RemoveEventCallback(0x1b58, this, &ZFEventManager::GiveUncollectedRewardsForBadEventCallback);
                return;
            }
            if (data->rankingTierCount == 0) {
                SEventRanking* ranking = GetCurrentEventRankingByEvent(id);
                if (ranking != nullptr) {
                    u32 rank = ranking->rank + 1;
                    bool found = false;
                    if ((f32)rank >= ranks[4] && (f32)rank <= ranks[5]) {
                        reward = items[2];
                        found = true;
                    } else if ((f32)rank >= ranks[2] && (f32)rank <= ranks[3]) {
                        reward = items[1];
                        found = true;
                    } else if ((f32)rank >= ranks[0] && (f32)rank <= ranks[1]) {
                        reward = items[0];
                        found = true;
                    } else {
                        state->unknown1F8 = 1;
                        UpdateEventState(data->id, 5, 1);
                    }
                    if (found && reward != 0) {
                        char text[0x80];
                        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "Reward for event: %s", data->name);
                        blSingleton<blPopup>::Instance()->ShowOKPopup("Event Reward", text);
                        LootManager* loot = blSingleton<LootManager>::Instance();
                        LootManager::SLoot* container = loot->CreateLootContainer(player->GetSceneObject());
                        blVec2 position = player->GetSceneObject()->GetWorldPos(1);
                        loot->AddLootItem(container, reward, 1, 1, 1, position.x, 0);
                        CollectedEndRewardsForEvent(data->id);
                        UpdateEventState(data->id, 5, 1);
                        episodes->ForceSave();
                    }
                }
            } else {
                UpdateEventState(data->id, 4, 1);
                SummaryStateEvent* summary = blSingleton<SummaryStateEvent>::Instance();
                L_SlideHudsOut();
                summary->SetCharacter(player);
                summary->SetEventID(data->id);
                blSingleton<blStateManager>::Instance()->PushState(summary);
            }
        }
    }
    RemoveEventCallback(0x1b58, this, &ZFEventManager::GiveUncollectedRewardsForBadEventCallback);
}

// 002f1330: for events not yet completed: "event begun" at the start of a pending one; "ends soon" two hours and
// "a day left" a day before the end of a running one.
void ZFEventManager::CreateEventLocalNotifications()
{
    char text[0x100];
    BlMemZero(text, sizeof(text));
    for (u32 i = 0; i < m_eventCount; i++) {
        SEvent* event = GetEventByID(m_events[i].id);
        const SPlayerEventState* state = GetPlayerEventState(m_events[i].id);
        if (event == nullptr || (state != nullptr && state->state >= 4))
            continue;
        int running = IsEventRunning(*event);
        int pending = IsEventPending(*event);
        blStringManager* strings = blSingleton<blStringManager>::Instance();
        const char* name = strings->GetLocalizedString(event->name, 0x81);
        strings->RemoveString(BlHash("event_name"));
        strings->AddString(BlHash("event_name"), name, 0);
        const char* begun = strings->GetString(BlHash("event_notification_eventbegun"));
        const char* dayLeft = strings->GetString(BlHash("event_notification_dayleft"));
        const char* endsSoon = strings->GetString(BlHash("event_notification_endssoon"));
        const char* play = strings->GetLocalizedString("Play ZAMF", 0x81);
        const char* endsSoonText = strings->GetLocalizedString(endsSoon, 0x81);
        const char* begunText = strings->GetLocalizedString(begun, 0x81);
        const char* dayLeftText = strings->GetLocalizedString(dayLeft, 0x81);
        if (running == 0) {
            if (pending != 0) {
                u32 until = TimeUntilEvent(*event);
                BlStrFillInVars_s(text, sizeof(text), begunText, BLOOReplacementStringLookupFunc, nullptr);
                BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + (f64)until, text, play, nullptr,
                    0, 0);
            }
        } else {
            u32 remaining = EventTimeRemaining(*event);
            if (remaining > 7199) {
                BlStrFillInVars_s(text, sizeof(text), endsSoonText, BLOOReplacementStringLookupFunc, nullptr);
                BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + (f64)(remaining - 7200), text,
                    play, nullptr, 0, 0);
            }
            if (remaining > 86399) {
                BlStrFillInVars_s(text, sizeof(text), dayLeftText, BLOOReplacementStringLookupFunc, nullptr);
                BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + (f64)(remaining - 86400), text,
                    play, nullptr, 0, 0);
            }
        }
    }
}

// 002ef218: states only move forward unless forced; the time of the change is kept.
blErrorCode ZFEventManager::UpdateEventState(u32 id, u32 state, int force)
{
    SPlayerEventState* player = GetPlayerEventStateNonConst(id);
    if (player == nullptr)
        return static_cast<blErrorCode>(13);
    if (force == 0 && state < player->state)
        return static_cast<blErrorCode>(4);
    player->state = state;
    GetApp()->FlagDirty();
    player->lastShown = (u32)BlSecondsSinceReferenceDate(0);
    return kBlErrorSuccess;
}

// 002eef6c: the active event first, then the newest registered one (the search starts one past the end, as in
// the original).
u32 ZFEventManager::GetEventByEpisodeName(u32 episode)
{
    if (m_pActiveEvent != nullptr && m_pActiveEvent->episode != 0 && m_pActiveEvent->episode == episode)
        return m_pActiveEvent->id;
    for (int i = (int)m_eventCount; i >= 0; i--) {
        u32 eventEpisode = m_events[i].episode;
        if (eventEpisode != 0 && eventEpisode == episode)
            return m_events[i].id;
    }
    return 0;
}

// 002eed40: hooks the currency drops the event has and shows it on the event hud.
blErrorCode ZFEventManager::SetActiveEvent(u32 id)
{
    for (u32 i = 0; i < m_eventCount; i++) {
        if (m_events[i].id == id) {
            RemoveAllEventCallbacks();
            m_pActiveEvent = &m_events[i];
            break;
        }
    }
    if (m_pActiveEvent == nullptr)
        return static_cast<blErrorCode>(13);
    if (m_pActiveEvent->currency.lootDropCount != 0)
        AddEventCallback(0x1771, this, &ZFEventManager::EvaluateEventCurrencyDrops, nullptr);
    if (m_pActiveEvent->currency.enemyDropCount != 0)
        AddEventCallback(0x1770, this, &ZFEventManager::EvaluateEventCurrencyDrops, nullptr);
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    eventHud->SetActiveEvent(m_pActiveEvent->id);
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (!blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI()) {
        eventHud->Show();
        eventHud->SlideIn();
        promoHud->SlideIn();
    }
    return kBlErrorSuccess;
}

// 002f1ddc: version 5 event json into event (zeroed first). On a bad episode block the whole json is deleted (as
// in the original).
blErrorCode ZFEventManager::ParseEventDataJSON(JSONNODE* json, SEvent& event)
{
    if (json == nullptr || json_empty(json))
        return static_cast<blErrorCode>(11);
    JSONNODE* root = json_get(json, "event");
    if (root == nullptr)
        return static_cast<blErrorCode>(12);
    JSONNODE* meta = json_get(root, "meta");
    if (meta == nullptr)
        return static_cast<blErrorCode>(12);
    if (json_as_int(json_get(meta, "event_version")) != 5)
        return static_cast<blErrorCode>(8);
    BlMemZero(&event, sizeof(SEvent));
    JSONNODE* name = json_get(root, "name");
    JSONNODE* id = json_get(root, "event_id");
    JSONNODE* description = json_get(root, "description");
    JSONNODE* levelMin = json_get(root, "playerlevel_min");
    JSONNODE* levelMax = json_get(root, "playerlevel_max");
    JSONNODE* smallIcon = json_get(root, "small_icon");
    JSONNODE* mediumIcon = json_get(root, "medium_icon");
    JSONNODE* largeIcon = json_get(root, "large_icon");
    JSONNODE* colour = json_get(root, "event_colour");
    JSONNODE* startDate = json_get(root, "start_date");
    JSONNODE* endDate = json_get(root, "end_date");
    JSONNODE* tierCount = json_get(root, "completion_tier_count");
    JSONNODE* rewardCount = json_get(root, "collection_reward_count");
    JSONNODE* topText = json_get(root, "top_reward_text");
    JSONNODE* bountyText = json_get(root, "bounty_reward_text");
    JSONNODE* teamText = json_get(root, "team_reward_text");
    JSONNODE* hintText = json_get(root, "hint_text");
    if (id == nullptr || name == nullptr || description == nullptr || levelMin == nullptr || levelMax == nullptr ||
        smallIcon == nullptr || mediumIcon == nullptr || largeIcon == nullptr || colour == nullptr ||
        startDate == nullptr || endDate == nullptr || tierCount == nullptr || rewardCount == nullptr ||
        topText == nullptr || bountyText == nullptr || teamText == nullptr || hintText == nullptr)
        return static_cast<blErrorCode>(12);
    JSONNODE* promo = json_get(root, "promo");
    if (promo == nullptr)
        return static_cast<blErrorCode>(12);
    JSONNODE* currency = json_get(root, "currency");
    if (currency == nullptr)
        return static_cast<blErrorCode>(12);
    JSONNODE* collectionRewards = json_get(root, "collection_rewards");
    if (collectionRewards == nullptr)
        return static_cast<blErrorCode>(12);
    JSONNODE* rankingTiers = json_get(root, "ranking_tiers");
    if (rankingTiers == nullptr)
        return static_cast<blErrorCode>(12);
    JSONNODE* episode = json_get(root, "episode");
    JSONNODE* teams = json_get(root, "teams");
    JSONNODE* factor = json_get(root, "team_reward_factor");
    JSONNODE* cap = json_get(root, "team_reward_cap");
    JSONNODE* startOffset = json_get(root, "event_start_offset");
    JSONNODE* endOffset = json_get(root, "event_end_offset");
    event.teamRewardFactor = 0.1f;
    if (factor != nullptr)
        event.teamRewardFactor = (f32)json_as_float(factor);
    event.teamRewardCap = 100;
    if (cap != nullptr)
        event.teamRewardCap = (u32)atoll(json_as_string(cap));
    event.startHours = 0;
    if (startOffset != nullptr)
        event.startHours = (u32)json_as_int(startOffset);
    event.endHours = 0;
    if (endOffset != nullptr)
        event.endHours = (u32)json_as_int(endOffset);
    const char* nameText = json_as_string(name);
    const char* descriptionText = json_as_string(description);
    const char* smallText = json_as_string(smallIcon);
    const char* mediumText = json_as_string(mediumIcon);
    const char* largeText = json_as_string(largeIcon);
    const char* colourText = json_as_string(colour);
    const char* startText = json_as_string(startDate);
    const char* endText = json_as_string(endDate);
    const char* idText = json_as_string(id);
    const char* topTextText = json_as_string(topText);
    const char* bountyTextText = json_as_string(bountyText);
    const char* teamTextText = json_as_string(teamText);
    const char* hintTextText = json_as_string(hintText);
    event.id = BlHash(idText);
    BlStrCpy(event.name, nameText, sizeof(event.name));
    BlStrCpy(event.description, descriptionText, sizeof(event.description));
    BlStrCpy(event.topRewardText, topTextText, sizeof(event.topRewardText));
    BlStrCpy(event.bountyRewardText, bountyTextText, sizeof(event.bountyRewardText));
    BlStrCpy(event.teamRewardText, teamTextText, sizeof(event.teamRewardText));
    BlStrCpy(event.hintText, hintTextText, sizeof(event.hintText));
    BlStrCpy(event.smallIcon, smallText, sizeof(event.smallIcon));
    BlStrCpy(event.mediumIcon, mediumText, sizeof(event.mediumIcon));
    BlStrCpy(event.largeIcon, largeText, sizeof(event.largeIcon));
    event.minLevel = (u32)json_as_int(levelMin);
    event.maxLevel = (u32)json_as_int(levelMax);
    event.colour = BlColour_FromHexString(colourText);
    event.start = BlDate_Parse(startText);
    event.end = BlDate_Parse(endText);
    if (ParseEventPromoJSON(promo, &event.promo) != 0)
        return static_cast<blErrorCode>(12);
    if (ParseEventCurrencyJSON(currency, &event.currency) != 0)
        return static_cast<blErrorCode>(12);
    event.progressRewardCount = (u32)json_as_int(rewardCount);
    if (event.progressRewardCount == 0)
        return static_cast<blErrorCode>(12);
    event.pProgressRewards = (SProgressReward*)malloc(event.progressRewardCount * sizeof(SProgressReward));
    if (event.pProgressRewards == nullptr)
        return static_cast<blErrorCode>(2);
    for (u32 i = 0;; i++) {
        JSONNODE* node = json_at(collectionRewards, i);
        if (node == nullptr)
            break;
        SEventCollectionReward reward;
        BlMemZero(&reward, sizeof(reward));
        if (ParseEventCollectionRewardJSON(node, &reward) != 0)
            break;
        event.pProgressRewards[i] = reward;
    }
    event.rankingTierCount = (u32)json_as_int(tierCount);
    if (event.rankingTierCount == 0)
        return static_cast<blErrorCode>(12);
    if (teams != nullptr) {
        JSONNODE* teamTierCount = json_get(teams, "team_tier_count");
        JSONNODE* teamTiers = json_get(teams, "team_tiers");
        event.teamTierCount = (u32)json_as_int(teamTierCount);
        u32 i = 0;
        JSONNODE* node;
        while ((node = json_at(teamTiers, i)) != nullptr) {
            SEventTeamTier tier;
            BlMemZero(&tier, sizeof(tier));
            // a bad tier is retried at the same index (as in the original).
            if (ParseEventTeamTierJSON(node, &tier) == 0) {
                memcpy(&event.teamTiers[i], &tier, sizeof(tier));
                i++;
            }
        }
    }
    // past ten tiers the loop never ends (as in the original).
    u32 i = 0;
    JSONNODE* node;
    while ((node = json_at(rankingTiers, i)) != nullptr) {
        if (i < 10) {
            SEventRankingTier tier;
            BlMemZero(&tier, sizeof(tier));
            if (ParseEventRankingTierJSON(node, &tier) != 0)
                break;
            memcpy(&event.rankingTiers[i], &tier, sizeof(tier));
            i++;
        }
    }
    if (episode != nullptr) {
        JSONNODE* episodeName = json_get(episode, "name");
        if (episodeName == nullptr) {
            json_delete(json);
            return static_cast<blErrorCode>(12);
        }
        event.episode = BlHash(json_as_string(episodeName));
    }
    return kBlErrorSuccess;
}

// 002eeedc: saves, drops the event's callbacks and hides the event hud (no null check, as in the original).
blErrorCode ZFEventManager::RemoveActiveEvent(u32 id)
{
    GetApp()->SaveGame(1);
    RemoveAllEventCallbacks();
    m_pActiveEvent = nullptr;
    blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud)->Hide();
    return kBlErrorSuccess;
}

// 002ee440: an offered or seen event (1 or 2) is started and made active.
blErrorCode ZFEventManager::StartEvent(u32 id)
{
    const SPlayerEventState* state = GetPlayerEventState(id);
    if (state == nullptr)
        return static_cast<blErrorCode>(12);
    if (state->state != 1 && state->state != 2)
        return static_cast<blErrorCode>(4);
    UpdateEventState(id, 3, 0);
    SetActiveEvent(id);
    return kBlErrorSuccess;
}

// 002edf90: a new event goes at the end (the oldest is dropped when full), a known one is overwritten; then the
// player gets an offered (1) state for it if there is none.
blErrorCode ZFEventManager::RegisterEvent(const SEvent& event)
{
    if (!IsEventIDRegistered(event.id)) {
        while (m_eventCount > 15) {
            m_events.RemoveAt(0);
            m_eventCount--;
        }
        memcpy(&m_events[m_eventCount++], &event, sizeof(SEvent));
    } else if (!OverWriteEvent(event)) {
        return static_cast<blErrorCode>(4);
    }
    SPlayerEventState state;
    BlMemZero(&state, sizeof(state));
    state.id = event.id;
    state.state = 1;
    if (GetPlayerEventState(event.id) == nullptr) {
        while (m_playerStateCount > 15) {
            m_playerStates.RemoveAt(0);
            m_playerStateCount--;
        }
        memcpy(&m_playerStates[m_playerStateCount++], &state, sizeof(SPlayerEventState));
    }
    return kBlErrorSuccess;
}

// 002ef0e0: the event is passed by value in the original.
int ZFEventManager::OverWriteEvent(const SEvent& event)
{
    for (u32 i = 0; i < m_eventCount; i++) {
        if (m_events[i].id == event.id) {
            UnloadEventData(&m_events[i]);
            memcpy(&m_events[i], &event, sizeof(SEvent));
            return 1;
        }
    }
    return 0;
}

// 002eec68
blErrorCode ZFEventManager::QuitEventEpisode(u32 id)
{
    SEvent* event = GetEventByID(id);
    SPlayerEventState* state = GetPlayerEventStateNonConst(id);
    if (event == nullptr || state == nullptr)
        return static_cast<blErrorCode>(11);
    if (!IsEventEpisode(*event))
        return static_cast<blErrorCode>(4);
    state->lastShown = 0;
    m_pActiveEvent = nullptr;
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    eventHud->Hide();
    eventHud->SlideOut();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideOut();
    return kBlErrorSuccess;
}

// rolls each drop table entry for the source; a hit gives event currency.
static void L_RollDrops(ZFEventManager* manager, blGuardedArray<ZFEventManager::SLootDropChance, 32>& drops, u32 count,
    const ZFEventCurrencyEvent* drop)
{
    u32 source = drop->source;
    u32 any = BlHash("any");
    for (u32 i = 0; i < count; i++) {
        ZFEventManager::SLootDropChance* chance = &drops[i];
        u32 j = 0;
        for (;;) {
            // a table with no matching roll gives nothing.
            if (chance == nullptr || j >= chance->typeCount)
                goto next;
            if ((chance->types[j] == source || chance->types[j] == any) && BlRandom_NextUInt(0, 100) <= chance->chance)
                break;
            j++;
        }
        {
            ZFEventManager::SEventReward reward;
            reward.type = BlHash("eventcurrency");
            reward.amount = BlRandom_NextUInt(chance->min, chance->max);
            reward.item = 0;
            manager->GenerateEventReward(&reward, drop->pObject, drop->unknown10);
        }
    next:;
    }
}

// 002ed4a4: the original repeats the loop for each event type.
void ZFEventManager::EvaluateEventCurrencyDrops(blEvent* event)
{
    if (m_pActiveEvent == nullptr || event == nullptr)
        return;
    const ZFEventCurrencyEvent* drop = static_cast<const ZFEventCurrencyEvent*>(event);
    if (event->m_type == 6000)
        L_RollDrops(this, m_pActiveEvent->currency.enemyDrops, m_pActiveEvent->currency.enemyDropCount, drop);
    else if (event->m_type == 0x1771)
        L_RollDrops(this, m_pActiveEvent->currency.lootDrops, m_pActiveEvent->currency.lootDropCount, drop);
}

// 002ee1b0: items and currencies go in a loot container (a new one at the player without one).
void ZFEventManager::GenerateEventReward(const SEventReward* reward, void* object, f32 unknown)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    LootManager* loot = blSingleton<LootManager>::Instance();
    LootManager::SLoot* container = (LootManager::SLoot*)object;
    if (object == nullptr)
        container = loot->CreateLootContainer(player->GetSceneObject());
    if (reward->type == BlHash("item")) {
        u32 item = reward->item;
        u32 amount = reward->amount;
        blVec2 position = player->GetSceneObject()->GetWorldPos(1);
        loot->AddLootItem(container, item, amount, 1, 1, position.x, 0);
    } else if (reward->type == BlHash("gamecurrency")) {
        DPlayer::EPlayerReward_Type type = DPlayer::kPlayerRewardUnknown7;
        if (reward->item == BlHash("gold"))
            type = DPlayer::kPlayerRewardGold;
        else if (reward->item == BlHash("cash"))
            type = DPlayer::kPlayerRewardCash;
        else if (reward->item == BlHash("xp"))
            type = DPlayer::kPlayerRewardXP;
        else if (reward->item == BlHash("energy"))
            type = DPlayer::kPlayerRewardEnergy;
        loot->AddReward(container, type, reward->amount, 1, 0.0f, 0);
    } else if (reward->type == BlHash("eventcurrency")) {
        loot->AddReward(container, DPlayer::kPlayerRewardEvent, reward->amount, 1, unknown, 700);
    } else if (reward->type == BlHash("customization")) {
        CustomizationManager* customization = blSingleton<CustomizationManager>::Instance();
        customization->RewardCustomization(customization->FindCustomizationIDByTag(reward->item));
        blStringManager* strings = blSingleton<blStringManager>::Instance();
        const char* title = strings->GetString(BlHash("customization_unlocked_title"));
        const char* text = strings->GetString(BlHash("customization_unlocked_message"));
        blPopup* popup = blSingleton<blPopup>::Instance();
        popup->ShowOKPopup(strings->GetLocalizedString(title, 0x81), strings->GetLocalizedString(text, 0x81));
    }
}

// 002ef3b4: the score of the step before index (0 for the first).
u32 ZFEventManager::GetScoreForCollectionReward(u32 id, u32 index)
{
    SEvent* event = GetEventByID(id);
    if (event == nullptr || index >= event->progressRewardCount)
        return 0;
    if (index == 0)
        return 0;
    return event->pProgressRewards[index - 1].score;
}

// 002efa84: the first step above the score.
const ZFEventManager::SProgressReward* ZFEventManager::GetProgressRewardsForScore(u32 id, u32 score)
{
    SEvent* event = GetEventByID(id);
    if (event != nullptr) {
        for (u32 i = 0; i < event->progressRewardCount; i++) {
            if (score < event->pProgressRewards[i].score)
                return &event->pProgressRewards[i];
        }
    }
    return nullptr;
}

// 002ef72c: the latest started event (start date up to today).
ZFEventManager::SEvent* ZFEventManager::GetMostRecentEvent()
{
    SEvent* recent = nullptr;
    for (u32 i = 0; i < m_eventCount; i++) {
        blDate today = BlDate_Today();
        if (m_events[i].start <= today) {
            if (recent == nullptr || m_events[i].start > recent->start)
                recent = &m_events[i];
        }
    }
    return recent;
}

// 002ef288: logs the step collected and moves the player to the next one.
blErrorCode ZFEventManager::CollectedProgressRewardsForEvent(u32 id)
{
    SPlayerEventState* state = GetPlayerEventStateNonConst(id);
    if (state == nullptr)
        return static_cast<blErrorCode>(13);
    SEvent* event = GetEventByID(id);
    u32 reward = event->pProgressRewards[state->tier].pRewards->item;
    LogPlayerMoneyEvent("Event_Progress_Reward", "EventName", static_cast<BlFlurryValType>(0), event->name, "Tier [#]",
        static_cast<BlFlurryValType>(1), &state->tier, "RewardName", static_cast<BlFlurryValType>(1), &reward,
        "team name", static_cast<BlFlurryValType>(0), blSingleton<blTeamManager>::Instance()->GetTeamName(), "blank",
        static_cast<BlFlurryValType>(0), "");
    state->tier++;
    state->lastShown = (u32)BlSecondsSinceReferenceDate(0);
    return kBlErrorSuccess;
}

// 002ef410: logs the end reward of the player's ranking tier.
blErrorCode ZFEventManager::CollectedEndRewardsForEvent(u32 id)
{
    SPlayerEventState* state = GetPlayerEventStateNonConst(id);
    if (state == nullptr)
        return static_cast<blErrorCode>(13);
    state->unknown1F8 = 1;
    SEvent* event = GetEventByID(id);
    u32 tier = GetPlayerEventTierIndex(id) + 1;
    if (event == nullptr || tier >= event->rankingTierCount)
        return static_cast<blErrorCode>(12);
    u32 reward = event->rankingTiers[tier].rewards[0].item;
    LogPlayerMoneyEvent("Event_Completion_Reward", "EventName", static_cast<BlFlurryValType>(0), event->name,
        "Tier [#]", static_cast<BlFlurryValType>(1), &tier, "RewardName", static_cast<BlFlurryValType>(1), &reward,
        "team name", static_cast<BlFlurryValType>(0), blSingleton<blTeamManager>::Instance()->GetTeamName(), "blank",
        static_cast<BlFlurryValType>(0), "");
    state->lastShown = (u32)BlSecondsSinceReferenceDate(0);
    return kBlErrorSuccess;
}

// 002ef540: a started event's score; the first step reached (one per call) pops its rewards.
blErrorCode ZFEventManager::UpdateLocalEventScore(u32 id, u32 score)
{
    blHudManager* huds = blSingleton<blHudManager>::Instance();
    SPlayerEventState* state = GetPlayerEventStateNonConst(id);
    if (state == nullptr)
        return static_cast<blErrorCode>(4);
    if (state->state != 3)
        return static_cast<blErrorCode>(4);
    state->score = score;
    int rewarded = 0;
    for (u32 i = state->tier; i < m_pActiveEvent->progressRewardCount && m_rewardPopupPending == 0; i++) {
        if (m_pActiveEvent->pProgressRewards[i].score <= score) {
            CompileRewardList(&m_pActiveEvent->pProgressRewards[i]);
            m_shownItemData = m_displayedItemData;
            BlMemZero(&m_displayedItemData, sizeof(m_displayedItemData));
            rewarded = 1;
            TriggerRewardPopup(id, state, 1, m_shownItemData.pObject);
            break;
        }
    }
    int pending = 0;
    if (rewarded == 0 && m_displayedItemData.pObject != nullptr)
        pending = 1;
    ((EventHud*)huds->GetHUD(kZAMF_EventHud))->UpdateToLatestEventProgress(rewarded, pending);
    return kBlErrorSuccess;
}

// 002f085c
void ZFEventManager::CompileRewardList(const SEventCollectionReward* reward)
{
    if (reward == nullptr)
        return;
    m_rewards.RemoveAllItems();
    for (u32 i = 0; i < reward->rewardCount; i++) {
        const SEventReward* item = &reward->pRewards[i];
        m_rewards.PushBack(item);
    }
}

// 002f08c4
int ZFEventManager::CompileRewardList(const SEventRankingTier* tier)
{
    if (tier == nullptr)
        return 0;
    m_rewards.RemoveAllItems();
    for (u32 i = 0; i < tier->rewardCount; i++) {
        const SEventReward* item = &tier->rewards[i];
        m_rewards.PushBack(item);
    }
    return 1;
}

// 002f0df0: the reward popup (type 0x10 for a completed event, 0x12 for a step); collecting claims the rewards.
// rank + 1 and the score ride in the option 2 and 3 data words, as the popup reads them.
void ZFEventManager::TriggerRewardPopup(u32 id, const SPlayerEventState* state, int progress, blSceneObject* object)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup::PopUpInformation info;
    BlMemZero(&info, sizeof(info));
    SEvent* event = GetEventByID(id);
    if (event == nullptr)
        return;
    strings->RemoveString(BlHash("event_name"));
    strings->AddString(BlHash("event_name"), event->name, 0);
    const char* title;
    const char* body;
    const char* button;
    if (progress == 0) {
        info.type = static_cast<blPopup::EPopUpType>(0x10);
        title = "event_complete_title";
        body = "event_complete_body";
        button = "event_complete_button";
    } else {
        info.type = static_cast<blPopup::EPopUpType>(0x12);
        title = "event_tier_complete_title";
        body = "event_tier_complete_body";
        button = "event_tier_complete_button";
    }
    BlStrCpy(info.title, strings->GetString(BlHash(title)), sizeof(info.title));
    BlStrCpy(info.text, strings->GetString(BlHash(body)), sizeof(info.text));
    BlStrCpy(info.option1Text, strings->GetString(BlHash(button)), sizeof(info.option1Text));
    info.pOption2Data = (void*)(uintptr_t)(GetLocalEventRank(id) + 1);
    info.pOption3Data = (void*)(uintptr_t)state->score;
    info.flagColour = event->colour;
    info.smallCurrencySprite = BlHash(event->smallIcon);
    info.largeCurrencySprite = BlHash(event->largeIcon);
    info.pItem = object;
    info.unknown3B4 = m_shownItemData.unknown0;
    blPopup::SetOption1Callback(&info, this, &ZFEventManager::ClaimPendingEventRewards, (void*)(uintptr_t)id);
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0x10), &info);
    m_rewardPopupPending = 1;
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ObjectiveComplete_1.wav"), 0, 0);
}

// 002f121c: the tier whose rank range holds the player's rank; past the end without a ranking or a match.
u32 ZFEventManager::GetPlayerEventTierIndex(u32 id)
{
    SEvent* event = GetEventByID(id);
    SEventRanking* ranking = GetCurrentEventRankingByEvent(id);
    if (ranking == nullptr)
        return event->rankingTierCount;
    for (u32 i = 0; i < event->rankingTierCount; i++) {
        if (!(event->rankingTiers[i].maxRank < ranking->rank || ranking->rank < event->rankingTiers[i].minRank))
            return i;
    }
    return event->rankingTierCount;
}

// 002f12cc
const ZFEventManager::SEventRankingTier* ZFEventManager::GetPlayerEventTier(u32 id)
{
    SEvent* event = GetEventByID(id);
    if (event == nullptr)
        return nullptr;
    u32 index = GetPlayerEventTierIndex(id);
    if (index >= event->rankingTierCount)
        return nullptr;
    return &event->rankingTiers[index];
}

// 002f0770: index picks the step (the name says first).
blSceneObject* ZFEventManager::GetFirstProgressRewardSceneObject(u32 index)
{
    if (m_pActiveEvent == nullptr)
        return nullptr;
    if (m_pActiveEvent->progressRewardCount == 0)
        return nullptr;
    return RewardSceneObject(m_pActiveEvent->pProgressRewards[index].pRewards);
}

// 002f07d0: the tier is clamped to the last one.
blSceneObject* ZFEventManager::GetFirstCompletionRewardSceneObject(u32 tier, const SEvent* event)
{
    if (event == nullptr)
        return nullptr;
    u32 index = tier;
    if (event->rankingTierCount <= tier)
        index = event->rankingTierCount - 1;
    if (event->rankingTiers[index].rewardCount == 0)
        return nullptr;
    return RewardSceneObject(&event->rankingTiers[index].rewards[0]);
}

// 002e99a4 is this object's copy of L_IsWeapon (card_factory.h).

// 002ea034: L_GetGoodsCustomization, this object's copy (zamf_utilities.h).

// 002e9b30: L_GetEquipmentValue, this object's copy (zamf_utilities.h).

// a ui sprite centred on its origin (the original repeats this for each currency).
static blSceneObject* L_CentredSprite(u32 sprite)
{
    u32 material = kZAMF_UIMaterial;
    blSceneObject* object = blSceneObject::CreateAsSprite(sprite, material, GetAtlasForDevice(kZAMF_UIAtlasName));
    object->FlipY();
    f32 x = object->GetWidth() * 0.5f;
    object->SetPosition(x, object->GetHeight() * -0.5f);
    return object;
}

// 002f00f0: the scene object shown for a reward, kept (with its amount and type) in the displayed item data.
blSceneObject* ZFEventManager::RewardSceneObject(const SEventReward* reward)
{
    CleanDisplayedItemData(&m_displayedItemData);
    blSceneObject* object = nullptr;
    if (reward == nullptr)
        return nullptr;
    if (reward->type == BlHash("gamecurrency")) {
        if (reward->item == BlHash("cash"))
            object = L_CentredSprite(BlHash("cash_icon_xlarge"));
        else if (reward->item == BlHash("gold"))
            object = L_CentredSprite(BlHash("gold_icon_large"));
        else if (reward->item == BlHash("xp"))
            object = L_CentredSprite(BlHash("xp_icon_xlarge"));
        else if (reward->item == BlHash("energy"))
            object = L_CentredSprite(BlHash("energy_icon_large"));
        m_displayedItemData.unknown0 = reward->amount;
    } else if (reward->type == BlHash("item")) {
        blLevelObject* level = blSingleton<ObjectFactory>::Instance()->CreateLoot(reward->item, kZAMF_SceneAtlas);
        if (level == nullptr) {
            m_displayedItemData.pLevelObject = nullptr;
            m_displayedItemData.unknown0 = 0;
            return nullptr;
        }
        object = level->GetSceneObject();
        if (!L_IsWeapon(level)) {
            if (!L_IsEquipment(level)) {
                f32 x = object->GetWidth() * 0.5f;
                object->SetPosition(x, object->GetHeight() * -0.5f);
                m_displayedItemData.unknown0 = 0;
            } else {
                object = ItemCardHelper(level, L_GetGoodsCustomization(level));
                level->GetSceneObject()->GetNode()->AddChild(object);
                m_displayedItemData.unknown0 = L_GetEquipmentValue(level);
            }
        } else {
            object->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("icon"), 0);
            m_displayedItemData.unknown0 = L_GetEquipmentValue(level);
        }
        m_displayedItemData.pLevelObject = level;
        level->SetLocked();
    } else if (reward->type == BlHash("eventcurrency")) {
        u32 material = kZAMF_UIMaterial;
        object = blSceneObject::CreateAsSprite(m_pActiveEvent->currency.sprite, material,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        object->FlipY();
        f32 x = object->GetWidth() * 0.5f;
        object->SetPosition(x, object->GetHeight() * -0.5f);
        m_displayedItemData.unknown0 = reward->amount;
    } else if (reward->type == BlHash("customization")) {
        u32 id = blSingleton<CustomizationManager>::Instance()->FindCustomizationIDByTag(reward->item);
        object = ItemCardHelper(nullptr, id);
        m_displayedItemData.unknown0 = 0;
    }
    m_displayedItemData.pObject = object;
    m_displayedItemData.type = reward->type;
    return object;
}

// 002f1670
ZFEventManager::SEventRanking* ZFEventManager::GetCurrentEventRankingByEvent(u32 id)
{
    u32 count = m_currentRankings.GetNumItems();
    for (u32 i = 0; i < count; i++) {
        if (m_currentRankings[i].eventID == id)
            return &m_currentRankings[i];
    }
    return nullptr;
}

// 002ebad8: by rank.
static int EventRankingSortFunc(const void* a, const void* b)
{
    const ZFEventManager::SEventRanking* left = (const ZFEventManager::SEventRanking*)a;
    const ZFEventManager::SEventRanking* right = (const ZFEventManager::SEventRanking*)b;
    if (left->rank == right->rank)
        return 0;
    if (right->rank < left->rank)
        return 1;
    return -1;
}

// 002ebb10: by rank.
static int GroupRankingSortFunc(const void* a, const void* b)
{
    const ZFEventManager::SGroupRanking* left = (const ZFEventManager::SGroupRanking*)a;
    const ZFEventManager::SGroupRanking* right = (const ZFEventManager::SGroupRanking*)b;
    if (left->rank == right->rank)
        return 0;
    if (right->rank < left->rank)
        return 1;
    return -1;
}

// 002f16e8: the queried ranking for the active event, else the player's own in the current list.
ZFEventManager::SEventRanking* ZFEventManager::GetCurrentEventRankingByPlayerID(const char* player)
{
    if (player == nullptr)
        return nullptr;
    if (m_pActiveEvent == nullptr)
        return nullptr;
    if (GetPlayerRankingForEvent(BlHash(player), m_pActiveEvent->id) != nullptr)
        return GetPlayerRankingForEvent(BlHash(player), m_pActiveEvent->id);
    for (u32 i = 0; i < m_currentRankings.GetNumItems(); i++) {
        if (BlHash(m_currentRankings[i].playerID) == BlHash(player) && m_pActiveEvent->id == m_currentRankings[i].eventID)
            return &m_currentRankings[i];
    }
    return nullptr;
}

// 002f199c
void ZFEventManager::SortCurrentEventRankings()
{
    m_currentRankings.Sort(EventRankingSortFunc);
}

// 002f1a48
ZFEventManager::SGroupRanking* ZFEventManager::GetGroupRankingForEvent(const char* group, u32 id)
{
    for (u32 i = 0; i < m_cachedGroupRanks.GetNumItems(); i++) {
        SGroupRanking* ranking = &m_cachedGroupRanks[i];
        if (BlHash(ranking->name) == BlHash(group) && ranking->eventID == id)
            return ranking;
    }
    return nullptr;
}

// 002f1ce4
void ZFEventManager::AddRankingToRecentQueryList(const SEventRanking& ranking)
{
    CachePlayerRank(ranking);
    m_recentQueryList.PushBack(ranking);
}

// 002f1d10
void ZFEventManager::ClearRecentQueryList()
{
    m_recentQueryList.RemoveAllItems();
}

// 002f1d2c: sorted by rank first.
blMutableArray<ZFEventManager::SEventRanking>* ZFEventManager::GetRecentRankingQueryList()
{
    m_recentQueryList.Sort(EventRankingSortFunc);
    return &m_recentQueryList;
}

// 002f1ad0: keeps the latest copy of each player's ranking (the cache is emptied past 256).
void ZFEventManager::CachePlayerRank(const SEventRanking& ranking)
{
    if (BlHash(ranking.playerID) == BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID()))
        printf("Ranking: %u %u", ranking.score, ranking.rank);
    for (u32 i = 0; i < m_cachedRanks.GetNumItems(); i++) {
        if (BlHash(m_cachedRanks[i].playerID) == BlHash(ranking.playerID) && m_cachedRanks[i].eventID == ranking.eventID) {
            memcpy(&m_cachedRanks[i], &ranking, sizeof(SEventRanking));
            return;
        }
    }
    if (m_cachedRanks.GetNumItems() > 0x100)
        m_cachedRanks.RemoveAllItems();
    m_cachedRanks.PushBack(ranking);
}

// 002f1c00
void ZFEventManager::CacheGroupRank(const SGroupRanking& ranking)
{
    for (u32 i = 0; i < m_cachedGroupRanks.GetNumItems(); i++) {
        if (BlHash(m_cachedGroupRanks[i].name) == BlHash(ranking.name) && m_cachedGroupRanks[i].eventID == ranking.eventID) {
            memcpy(&m_cachedGroupRanks[i], &ranking, sizeof(SGroupRanking));
            return;
        }
    }
    if (m_cachedGroupRanks.GetNumItems() > 0x100)
        m_cachedGroupRanks.RemoveAllItems();
    m_cachedGroupRanks.PushBack(ranking);
}

// 002f1d60
void ZFEventManager::AddGroupRankingToRecentQueryList(const SGroupRanking& ranking)
{
    CacheGroupRank(ranking);
    m_recentGroupQueryList.PushBack(ranking);
}

// 002f1d8c
void ZFEventManager::ClearRecentGroupQueryList()
{
    m_recentGroupQueryList.RemoveAllItems();
}

// 002f1da8
blMutableArray<ZFEventManager::SGroupRanking>* ZFEventManager::GetRecentGroupRankingQueryList()
{
    m_recentGroupQueryList.Sort(GroupRankingSortFunc);
    return &m_recentGroupQueryList;
}

// 002f17fc: the player's own ranking takes the local score.
void ZFEventManager::UpdatePlayerEventRanking(const SEventRanking& ranking)
{
    SEventRanking copy;
    memcpy(&copy, &ranking, sizeof(SEventRanking));
    if (BlHash(copy.playerID) == BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID())) {
        const SPlayerEventState* state = GetPlayerEventState(ranking.eventID);
        if (state != nullptr)
            copy.score = state->score;
    }
    for (u32 i = 0; i < m_currentRankings.GetNumItems(); i++) {
        SEventRanking* current = &m_currentRankings[i];
        if (BlHash(current->playerID) == BlHash(copy.playerID) && current->eventID == copy.eventID) {
            BlStrCpy(current->playerID, copy.playerID, 0x28);
            BlStrCpy(current->name, copy.name, 0x20);
            current->rank = copy.rank;
            current->score = copy.score;
            CachePlayerRank(*current);
            return;
        }
    }
    m_currentRankings.PushBack(copy);
    CachePlayerRank(copy);
}

// 002f0bd4: the team mate on the player's team with the most uncollected score.
ZFEventManager::STeamAllyData* ZFEventManager::GetMaximumCollectableTeamAllyData()
{
    if (m_pActiveEvent == nullptr)
        return nullptr;
    SPlayerEventState* state = GetPlayerEventStateNonConst(m_pActiveEvent->id);
    if (state == nullptr)
        return nullptr;
    u32 best = 0;
    u32 index = 0xffffffff;
    for (u32 i = 0; i < state->allyCount; i++) {
        STeamAllyData* ally = &state->allies[i];
        if (blSingleton<blTeamManager>::Instance()->IsOnTeam(ally->playerID) && best < ally->score - ally->collected) {
            index = i;
            best = ally->score - ally->collected;
        }
    }
    if (index == 0xffffffff)
        return nullptr;
    return &state->allies[index];
}

// 002f0930: another player's score is kept (up to ten team mates).
void ZFEventManager::UpdateTeamAlly(u32 player, const SEventRanking& ranking)
{
    SEvent* event = GetActiveEventData();
    if (event == nullptr)
        return;
    SPlayerEventState* state = GetPlayerEventStateNonConst(event->id);
    if (state == nullptr)
        return;
    if (BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID()) == player)
        return;
    for (u32 i = 0; i < state->allyCount; i++) {
        STeamAllyData* ally = &state->allies[i];
        if (BlHash(ally->playerID) == player) {
            ally->score = ranking.score;
            return;
        }
    }
    if (state->allyCount < 10) {
        STeamAllyData* ally = &state->allies[state->allyCount];
        BlStrCpy(ally->playerID, ranking.playerID, sizeof(ally->playerID));
        ally->score = ranking.score;
        ally->collected = 0;
        state->allyCount++;
    }
}

// 002f06c0: the rewards of the team tier holding the team's rank.
const ZFEventManager::SEventReward* ZFEventManager::GetTeamRewards(const SGroupRanking* ranking)
{
    if (ranking == nullptr)
        return nullptr;
    SEvent* event = GetEventByID(ranking->eventID);
    if (event == nullptr)
        return nullptr;
    for (u32 i = 0; i < event->teamTierCount; i++) {
        SEventTeamTier* tier = &event->teamTiers[i];
        if (tier->teamStartRank <= ranking->rank + 1 && ranking->rank + 1 <= tier->teamEndRank &&
            tier->playerStartRank < 2 && tier->playerEndRank != 0)
            return &tier->rewards[0];
    }
    return nullptr;
}

// 002ef6e0: the player's rank in the active event (the id is not used).
u32 ZFEventManager::GetLocalEventRank(u32 id)
{
    const char* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
    if (player != nullptr) {
        SEventRanking* ranking = GetCurrentEventRankingByPlayerID(player);
        if (ranking != nullptr)
            return ranking->rank;
    }
    return 0;
}

// 002f3030: the node name is the event id, its value the rank.
blErrorCode ZFEventManager::ParseScoreJSON(JSONNODE* json, SEventRanking* ranking)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    BlMemZero(ranking, sizeof(SEventRanking));
    const char* name = json_name(json);
    ranking->rank = (u32)json_as_int(json);
    ranking->eventID = (u32)atoll(name);
    return kBlErrorSuccess;
}

// 002f2e64
blErrorCode ZFEventManager::ParseRewardJSON(JSONNODE* json, SEventReward* reward)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    JSONNODE* amount = json_get(json, "amount");
    JSONNODE* item = json_get(json, "loot_id");
    JSONNODE* type = json_get(json, "type");
    if (amount == nullptr || item == nullptr || type == nullptr)
        return static_cast<blErrorCode>(12);
    reward->amount = (u32)json_as_int(amount);
    reward->item = BlHash(json_as_string(item));
    reward->type = BlHash(json_as_string(type));
    return kBlErrorSuccess;
}

// 002f308c: the node name is the player id.
blErrorCode ZFEventManager::ParseSimpleRankingJSON(JSONNODE* json, SEventRanking* ranking)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    BlMemZero(ranking, sizeof(SEventRanking));
    JSONNODE* score = json_get(json, "score");
    JSONNODE* rank = json_get(json, "rank");
    if (score == nullptr || rank == nullptr)
        return static_cast<blErrorCode>(12);
    const char* name = json_name(json);
    u32 scoreValue = (u32)json_as_int(score);
    u32 rankValue = (u32)json_as_int(rank);
    BlStrCpy(ranking->name, "", sizeof(ranking->name));
    BlStrCpy(ranking->playerID, name, sizeof(ranking->playerID));
    ranking->score = scoreValue;
    ranking->rank = rankValue;
    return kBlErrorSuccess;
}

// 002f3174
blErrorCode ZFEventManager::ParseRankingJSON(JSONNODE* json, u32 id, SEventRanking* ranking)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    BlMemZero(ranking, sizeof(SEventRanking));
    JSONNODE* name = json_get(json, "char_name");
    JSONNODE* player = json_get(json, "char_id");
    JSONNODE* score = json_get(json, "score");
    JSONNODE* rank = json_get(json, "rank");
    if (name == nullptr || player == nullptr || score == nullptr || rank == nullptr)
        return static_cast<blErrorCode>(12);
    const char* nameText = json_as_string(name);
    const char* playerText = json_as_string(player);
    u32 scoreValue = (u32)json_as_int(score);
    u32 rankValue = (u32)json_as_int(rank);
    BlStrCpy(ranking->name, nameText, sizeof(ranking->name));
    BlStrCpy(ranking->playerID, playerText, sizeof(ranking->playerID));
    ranking->score = scoreValue;
    ranking->rank = rankValue;
    ranking->eventID = id;
    return kBlErrorSuccess;
}

// 002f329c
blErrorCode ZFEventManager::ParseGroupRankingJSON(JSONNODE* json, u32 id, SGroupRanking* ranking)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    BlMemZero(ranking, sizeof(SGroupRanking));
    JSONNODE* group = json_get(json, "group_id");
    JSONNODE* score = json_get(json, "score");
    JSONNODE* rank = json_get(json, "rank");
    if (group == nullptr || score == nullptr || rank == nullptr)
        return static_cast<blErrorCode>(12);
    const char* groupText = json_as_string(group);
    u32 scoreValue = (u32)json_as_int(score);
    u32 rankValue = (u32)json_as_int(rank);
    BlStrCpy(ranking->name, groupText, sizeof(ranking->name));
    ranking->score = scoreValue;
    ranking->rank = rankValue;
    ranking->eventID = id;
    return kBlErrorSuccess;
}

// 002f2f18: only fails when every key is missing (a missing one reads as 0, as in the original).
blErrorCode ZFEventManager::ParseEventLootChanceJSON(JSONNODE* json, SLootDropChance* chance)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    JSONNODE* names = json_get(json, "name_list");
    JSONNODE* percent = json_get(json, "percent_chance");
    JSONNODE* min = json_get(json, "min_amount");
    JSONNODE* max = json_get(json, "max_amount");
    if (names == nullptr && percent == nullptr && min == nullptr && max == nullptr)
        return static_cast<blErrorCode>(12);
    chance->min = (u32)json_as_int(min);
    chance->max = (u32)json_as_int(max);
    chance->chance = (u32)json_as_int(percent);
    u32 i = 0;
    for (;;) {
        JSONNODE* name = json_at(names, i);
        if (name == nullptr)
            break;
        chance->types[i] = BlHash(json_as_string(name));
        i++;
    }
    chance->typeCount = i;
    return kBlErrorSuccess;
}

// 002f2d38: past five rewards the loop never ends (as in the original).
blErrorCode ZFEventManager::ParseEventRankingTierJSON(JSONNODE* json, SEventRankingTier* tier)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    JSONNODE* start = json_get(json, "start_rank");
    JSONNODE* end = json_get(json, "end_rank");
    JSONNODE* count = json_get(json, "num_completion_rewards");
    u32 startRank = (u32)json_as_int(start);
    u32 endRank = (u32)json_as_int(end);
    u32 rewardCount = (u32)json_as_int(count);
    tier->minRank = startRank;
    tier->maxRank = endRank;
    tier->rewardCount = rewardCount;
    JSONNODE* rewards = json_get(json, "completion_rewards");
    if (rewards != nullptr) {
        u32 i = 0;
        JSONNODE* node;
        while ((node = json_at(rewards, i)) != nullptr) {
            if (i < 5) {
                SEventReward reward;
                BlMemZero(&reward, sizeof(reward));
                if (ParseRewardJSON(node, &reward) == 0)
                    tier->rewards[i] = reward;
                i++;
            }
        }
    }
    return kBlErrorSuccess;
}

// 002f2a78: the rewards array is allocated here (freed by UnloadEventData).
blErrorCode ZFEventManager::ParseEventCollectionRewardJSON(JSONNODE* json, SEventCollectionReward* reward)
{
    JSONNODE* count = json_get(json, "num_rewards");
    JSONNODE* rewards = json_get(json, "rewards");
    JSONNODE* at = json_get(json, "at");
    if (count == nullptr || rewards == nullptr || at == nullptr)
        return static_cast<blErrorCode>(12);
    reward->rewardCount = (u32)json_as_int(count);
    reward->score = (u32)json_as_int(at);
    reward->pRewards = nullptr;
    if (reward->rewardCount != 0)
        reward->pRewards = (SEventReward*)malloc(reward->rewardCount * sizeof(SEventReward));
    u32 added = 0;
    u32 i = 0;
    for (;;) {
        JSONNODE* node = json_at(rewards, i);
        if (node == nullptr)
            break;
        SEventReward item;
        BlMemZero(&item, sizeof(item));
        if (ParseRewardJSON(node, &item) == 0)
            reward->pRewards[added++] = item;
        i++;
    }
    return kBlErrorSuccess;
}

// 002f2bac
blErrorCode ZFEventManager::ParseEventTeamTierJSON(JSONNODE* json, SEventTeamTier* tier)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    JSONNODE* teamStart = json_get(json, "team_start_rank");
    JSONNODE* teamEnd = json_get(json, "team_end_rank");
    JSONNODE* playerStart = json_get(json, "player_start_rank");
    JSONNODE* playerEnd = json_get(json, "player_end_rank");
    JSONNODE* count = json_get(json, "num_rewards");
    JSONNODE* rewards = json_get(json, "rewards");
    if (teamStart == nullptr || teamEnd == nullptr || playerStart == nullptr || playerEnd == nullptr ||
        count == nullptr || rewards == nullptr)
        return static_cast<blErrorCode>(11);
    tier->rewardCount = (u32)json_as_int(count);
    tier->teamStartRank = (u32)json_as_int(teamStart);
    tier->teamEndRank = (u32)json_as_int(teamEnd);
    tier->playerStartRank = (u32)json_as_int(playerStart);
    tier->playerEndRank = (u32)json_as_int(playerEnd);
    for (u32 i = 0;; i++) {
        JSONNODE* node = json_at(rewards, i);
        if (node == nullptr)
            break;
        SEventReward reward;
        BlMemZero(&reward, sizeof(reward));
        if (ParseRewardJSON(node, &reward) == 0)
            tier->rewards[i] = reward;
    }
    return kBlErrorSuccess;
}

// reads up to 32 drop chances; a bad entry is retried at the same index (as in the original).
static u32 L_ParseDropList(JSONNODE* list, blGuardedArray<ZFEventManager::SLootDropChance, 32>& drops)
{
    u32 i = 0;
    do {
        JSONNODE* node = json_at(list, i);
        if (node == nullptr)
            break;
        ZFEventManager::SLootDropChance chance;
        BlMemZero(&chance, sizeof(chance));
        if (ZFEventManager::ParseEventLootChanceJSON(node, &chance) == 0) {
            drops[i] = chance;
            i++;
        }
    } while (i < 0x20);
    return i;
}

// 002f2890
blErrorCode ZFEventManager::ParseEventCurrencyJSON(JSONNODE* json, SEventCurrency* currency)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    JSONNODE* name = json_get(json, "name");
    JSONNODE* sprite = json_get(json, "sprite_name");
    JSONNODE* identifier = json_get(json, "identifier");
    const char* nameText = json_as_string(name);
    const char* spriteText = json_as_string(sprite);
    const char* idText = json_as_string(identifier);
    BlStrCpy(currency->name, nameText, sizeof(currency->name));
    currency->id = BlHash(idText);
    currency->sprite = BlHash(spriteText);
    currency->lootDropCount = L_ParseDropList(json_get(json, "scavenge"), currency->lootDrops);
    currency->enemyDropCount = L_ParseDropList(json_get(json, "enemy_kill"), currency->enemyDrops);
    return kBlErrorSuccess;
}

// 002f27a4
blErrorCode ZFEventManager::ParseEventPromoJSON(JSONNODE* json, SEventPromo* promo)
{
    if (json == nullptr)
        return static_cast<blErrorCode>(11);
    JSONNODE* image = json_get(json, "image");
    JSONNODE* leadup = json_get(json, "leadup_time");
    JSONNODE* active = json_get(json, "active_reminder_period");
    JSONNODE* inactive = json_get(json, "inactive_reminder_period");
    if (image == nullptr || active == nullptr || inactive == nullptr || leadup == nullptr)
        return static_cast<blErrorCode>(12);
    BlStrCpy(promo->image, json_as_string(image), sizeof(promo->image));
    promo->activeReminderPeriod = (u32)json_as_int(active);
    promo->inactiveReminderPeriod = (u32)json_as_int(inactive);
    promo->leadupMinutes = (u32)json_as_int(leadup);
    return kBlErrorSuccess;
}

// 002efbb8: hands out the compiled rewards; the event id is the callback's user data.
void ZFEventManager::ClaimPendingEventRewards(blEvent* event)
{
    for (u32 i = 0; i < m_rewards.GetNumItems(); i++)
        GenerateEventReward(m_rewards[i], nullptr, 0.0f);
    u32 id = (u32)(uintptr_t)event->m_pUserData;
    if (!HasPlayerCompletedEvent(id))
        CollectedProgressRewardsForEvent(id);
    else
        CollectedEndRewardsForEvent(id);
    CleanDisplayedItemData(&m_shownItemData);
    BlMemZero(&m_shownItemData, sizeof(m_shownItemData));
    GetApp()->FlagDirty();
    m_rewardPopupPending = 0;
}

// 002e9968: L_IsEquipment, this object's copy (zamf_utilities.h).

// 002f0cc4: currencies delete their scene object; customizations and equipment items also delete their card.
void ZFEventManager::CleanDisplayedItemData(SDisplayedItemData* data)
{
    bool deleteCard = false;
    if (data == nullptr || data->pObject == nullptr)
        return;
    if (data->type == BlHash("gamecurrency") || data->type == BlHash("eventcurrency")) {
        if (data->pObject != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(data->pObject);
            data->pObject = nullptr;
        }
        data->pObject = nullptr;
    } else if (data->type == BlHash("customization")) {
        data->pObject = nullptr;
        deleteCard = true;
    } else if (data->type == BlHash("item")) {
        deleteCard = L_IsEquipment(data->pLevelObject);
        if (data->pLevelObject != nullptr) {
            data->pLevelObject->ClearLocked();
            data->pLevelObject->Recycle();
            data->pLevelObject = nullptr;
        }
    }
    if (deleteCard) {
        void* card = data->pCard;
        data->pCard = nullptr;
        operator delete(card);
    }
}

// 002f0a6c: the team mate's new score (times the event's factor, capped) is given as event currency.
void ZFEventManager::CollectFromAlly(u32 player)
{
    if (m_pActiveEvent == nullptr)
        return;
    SPlayerEventState* state = GetPlayerEventStateNonConst(m_pActiveEvent->id);
    if (state == nullptr)
        return;
    for (u32 i = 0; i < state->allyCount; i++) {
        STeamAllyData* ally = &state->allies[i];
        if (BlHash(ally->playerID) != player)
            continue;
        if (ally->score < ally->collected) {
            ally->collected = ally->score;
            return;
        }
        f32 share = (f32)(ally->score - ally->collected) * m_pActiveEvent->teamRewardFactor;
        u32 amount = BlClamp((u32)BlRound(share), 0u, m_pActiveEvent->teamRewardCap);
        // the player's position is read and dropped (as in the original).
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->GetWorldPos(1);
        SEventReward reward;
        BlMemZero(&reward, sizeof(reward));
        reward.amount = amount;
        reward.type = BlHash("eventcurrency");
        GenerateEventReward(&reward, nullptr, 0.0f);
        ally->collected = ally->score;
        return;
    }
}

// one piece of an old event record copied into the new one.
struct SEventCopy {
    u32 from;
    u32 to;
    u32 size;
};

// converts the 16 saved events of the section from oldSize to newSize records (the ARM bytes), then writes them to
// the event's destination. The buffers are function statics here (stack locals in the original).
static void L_ConvertEvents(blSerializationEvent* event, u32 version, u32 checkSize, u32 oldSize, u32 newSize,
    const SEventCopy* copies, u32 copyCount, u8* converted, void (*fixup)(u8* record) = nullptr)
{
    if (event == nullptr || event->m_pSection == nullptr || event->m_pSection->value2 != version ||
        event->m_pSection->size != checkSize)
        return;
    static u8 s_record[0x1300];
    for (u32 i = 0; i < 16; i++) {
        BlMemCpy(s_record, event->m_pSection->data + i * oldSize, oldSize);
        u8* record = converted + i * newSize;
        BlMemZero(record, newSize);
        for (u32 j = 0; j < copyCount; j++)
            BlMemCpy(record + copies[j].to, s_record + copies[j].from, copies[j].size);
        if (fixup != nullptr)
            fixup(record);
    }
    event->m_pSection->size = newSize * 16;
    event->m_pSection->value2 = version + 1;
    BlMemCpy(event->m_pUserData, converted, newSize * 16);
}

// 002ece18: the currency block moved to 0x1b8, the episode word to 0xdc8.
void ZFEventManager::EventSaveDataV1ToV2(blSerializationEvent* event)
{
    static const SEventCopy kCopies[] = {{0, 0, 0x12c}, {0x12c, 0x1b8, 0x93c}, {0xa70, 0xdc8, 4}};
    static u8 s_converted[0xdcc * 16];
    L_ConvertEvents(event, 1, 0xa740, 0xa74, 0xdcc, kCopies, 3, s_converted);
}

// 002ed018: the episode word moved to 0x10ec.
void ZFEventManager::EventSaveDataV2ToV3(blSerializationEvent* event)
{
    static const SEventCopy kCopies[] = {{0, 0, 0xdc8}, {0xdc8, 0x10ec, 4}};
    static u8 s_converted[0x12f0 * 16];
    L_ConvertEvents(event, 2, 0xdcc0, 0xdcc, 0x12f0, kCopies, 2, s_converted);
}

// the new V4 words: 0 at 0x12f0, 100 at 0x12f4, 0.1 at 0x12f8.
static void L_EventV4Defaults(u8* record)
{
    u32 zero = 0;
    u32 hundred = 100;
    f32 tenth = 0.1f;
    BlMemCpy(record + 0x12f4, &hundred, 4);
    BlMemCpy(record + 0x12f8, &tenth, 4);
    BlMemCpy(record + 0x12f0, &zero, 4);
}

// 002ed1dc: three words added at the end.
void ZFEventManager::EventSaveDataV3ToV4(blSerializationEvent* event)
{
    static const SEventCopy kCopies[] = {{0, 0, 0x12f0}};
    static u8 s_converted[0x12fc * 16];
    L_ConvertEvents(event, 3, 0x12f00, 0x12f0, 0x12fc, kCopies, 1, s_converted, L_EventV4Defaults);
}

// 002ed350: one word added at the end. It checks for the V3 size, so it never runs on a V4 list (as in the
// original), and nothing calls it.
void ZFEventManager::EventSaveDataV4ToV5(blSerializationEvent* event)
{
    static const SEventCopy kCopies[] = {{0, 0, 0x12fc}};
    static u8 s_converted[0x1300 * 16];
    L_ConvertEvents(event, 4, 0x12f00, 0x12fc, 0x1300, kCopies, 1, s_converted);
}

// 002e93d8: the card callbacks of reward cards do nothing.
void ZFEventManager::Dummy(blEvent* event)
{
}

// 002eff88: a customization reward's card (the equip icon), kept in the displayed item data; returns its scene object.
blSceneObject* ZFEventManager::ItemCardHelper(blLevelObject* object, u32 customization)
{
    char name[0x80];
    CardFactory<ZFEventManager>::SItemCard* card = new CardFactory<ZFEventManager>::SItemCard;
    memset(card, 0, sizeof(*card));
    BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "EquipIcon");
    CustomizationManager::SCustomization* data =
        blSingleton<CustomizationManager>::Instance()->GetCustomizationByID(customization);
    if (data == nullptr)
        return card->pCard;
    *card = CardFactory<ZFEventManager>::CreateCard(name, object, 0, data, 0x4000, this, &ZFEventManager::Dummy,
        &ZFEventManager::Dummy, &ZFEventManager::Dummy);
    card->pCard->SetTouchable(0);
    card->pCard->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    card->pCard->HideBl2DSprite(BlHash("card"));
    m_displayedItemData.pCard = card;
    return card->pCard;
}
