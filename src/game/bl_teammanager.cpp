// teams: the player's team, its ranking and its cached players.
#include "bl_teammanager.h"

#include "Decomp.h"
#include "bl_web.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "todo_hud.h"
#include "zamf_utilities.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_timer.h"

// set up by this object's static init (00152c80, _INIT_16 001530f8) after zamf_utilities.h's statics.
static u32 s_serializationTeamData = BlHash("serialization_team_data"); // 0040df70
static u32 s_teamSaveInfo = BlHash("TeamSaveInfo");                    // 0040df74

// 00150764
blTeamManager::blTeamManager()
{
    BlMemZero(&m_team, sizeof(m_team));
    BlMemZero(&m_save, sizeof(m_save));
    BlMemZero(&m_cachedTeamPlayers, sizeof(m_cachedTeamPlayers));
    BlMemZero(&m_teamRanking, sizeof(m_teamRanking));
    m_teamRanking.rank = 0xffffffff;
    m_teamRanking.score = 0xffffffff;
    m_numCachedTeamPlayers = 0;
    m_unknown4B0 = 0;
    m_unknown15B4 = 0;
    m_unknown15B0 = 0;
    m_unknown15B8 = 0;
    m_teamsDisabled = 0;
}

// 00150854
blTeamManager::~blTeamManager()
{
}

// 001508c8
void blTeamManager::Init()
{
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<TeamSaveData, blTeamManager>(
        s_serializationTeamData, s_teamSaveInfo, 1, &m_save, this, &blTeamManager::OnConflictedSaveData);
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    if (BlWeb_RemoteConstUIntVal(web, BlHash("zamf_team_disable"), 0) != 0)
        m_teamsDisabled = 1;
    bool disable;
    if (BlWeb_RemoteConstUIntVal(web, BlHash("zamf_team_non_english_disable"), 0) != 0 &&
        BlStrCmp(BlGetDeviceLanguage(), "en") != 0)
        disable = true;
    else
        disable = false;
    if (disable)
        m_teamsDisabled = 1;
    RefreshTeamData(nullptr);
}

// 0017e9d0
const char* blTeamManager::GetTeamName()
{
    return m_unknown15B4 == 0 ? m_save.name : "";
}

// 0015141c
int blTeamManager::IsOnTeam(u32 player)
{
    if (BlHash(m_team.name) == BlHash(m_save.name)) {
        for (u32 i = 0; i < 10; i++) {
            if (BlHash(m_team.members[i].name) == player)
                return 1;
        }
    }
    return 0;
}

// 00150f4c
void blTeamManager::LeaveTeam(int unknown)
{
    if (m_unknown15B4 != 0)
        return;
    ZFMultiplayer* events = blSingleton<ZFMultiplayer>::Instance();
    blSingleton<ZFMultiplayer>::Instance()->LeaveGroup(m_team.name, m_save.token);
    if (unknown == 0) {
        m_unknown15B4 = 1;
        events->AddEventCallback<blTeamManager>(0x1bc8, this, &blTeamManager::LeaveGroupCallback, nullptr);
        events->AddEventCallback<blTeamManager>(0x1bc9, this, &blTeamManager::LeaveGroupCallback, nullptr);
    } else {
        ZFGroupEvent event(0x1bc9, nullptr);
        LeaveGroupCallback(&event);
    }
}

// 001509d0: every 30 s asks for the team's info (at most every 5 s), its rank and the player's summary.
void blTeamManager::RefreshTeamData(blEvent* event)
{
    char category[0x80];
    int delay = 30;
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    blSingleton<blTimer>::Instance()->RemoveDelay<blTeamManager>(this, &blTeamManager::RefreshTeamData, nullptr);
    if (m_teamsDisabled != 0)
        return;
    if (m_save.name[0] != '\0') {
        u32 now = (u32)BlSecondsSinceReferenceDate(0);
        if (now < (u32)m_unknown4B0)
            m_unknown4B0 = now;
        if (now - m_unknown4B0 < 6) {
            delay = (m_unknown4B0 - now) + 5;
        } else {
            m_unknown4B0 = now;
            multiplayer->GroupInfoSingle(m_save.name, nullptr);
            multiplayer->AddEventCallback<blTeamManager>(0x1bc2, this, &blTeamManager::OnGroupInfoUpdated, nullptr);
            multiplayer->AddEventCallback<blTeamManager>(0x1bc3, this, &blTeamManager::OnGroupInfoNotFound, nullptr);
            ZFEventManager::SEvent* active = blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
            if (active == nullptr)
                active = blSingleton<ZFEventManager>::Instance()->GetMostRecentEvent();
            if (active != nullptr) {
                BlStrPrintf(__FILE__, __LINE__, category, 0x80, "%u", active->id);
                multiplayer->GetMyGroupRankForEvent(category);
                multiplayer->AddEventCallback<blTeamManager>(0x1b5b, this, &blTeamManager::RankReady, nullptr);
            }
        }
    }
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer() != nullptr)
        multiplayer->GetCharacterSummary("", blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
    blSingleton<blTimer>::Instance()->AddDelay<blTeamManager>(delay * 1000, this, &blTeamManager::RefreshTeamData,
        nullptr, 0);
}

// 00151024 (run22 stub)
void blTeamManager::KickPlayer(u32 player)
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    if (m_teamsDisabled != 0)
        return;
    u32 found = 0xffffffff;
    for (u32 i = 0; found == 0xffffffff && i < 10; i++) {
        if (BlHash(m_team.members[i].name) == player)
            found = i;
    }
    if (found == 0xffffffff) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ BAD PLAYER", "D_ Player not kicked because of bad UUID");
        return;
    }
    // the header's parameter names do not match this order (team name, token, player)
    multiplayer->KickPlayer(m_team.name, m_save.token, m_team.members[found].name);
    BlMemZero(&m_team.members[found], sizeof(m_team.members[found]));
    multiplayer->AddEventCallback<blTeamManager>(0x1bc6, this, &blTeamManager::KickPlayerCallback, nullptr);
    multiplayer->AddEventCallback<blTeamManager>(0x1bc7, this, &blTeamManager::KickPlayerCallback, nullptr);
}

// 00151180
void blTeamManager::KickPlayer(const char* player)
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    if (m_teamsDisabled != 0)
        return;
    multiplayer->KickPlayer(m_team.name, m_save.token, player);
    for (u32 i = 0; i < 10; i++) {
        if (BlHash(m_team.members[i].name) == BlHash(player))
            BlMemZero(&m_team.members[i], sizeof(m_team.members[i]));
    }
    multiplayer->AddEventCallback<blTeamManager>(0x1bc6, this, &blTeamManager::KickPlayerCallback, nullptr);
    multiplayer->AddEventCallback<blTeamManager>(0x1bc7, this, &blTeamManager::KickPlayerCallback, nullptr);
}

// 00150e94 (run24 stub)
void blTeamManager::JoinTeam(const char* team)
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    if (m_teamsDisabled != 0 || IsTeamsBusy() != 0)
        return;
    m_unknown15B0 = 1;
    multiplayer->JoinGroup(team);
    multiplayer->AddEventCallback<blTeamManager>(0x1bbf, this, &blTeamManager::JoinGroupCallback, nullptr);
    multiplayer->AddEventCallback<blTeamManager>(0x1bc0, this, &blTeamManager::JoinGroupCallback, nullptr);
}

// 0014e078 (run24 stub)
int blTeamManager::IsTeamsBusy()
{
    if (m_unknown15B4 == 0 && m_unknown15B0 == 0 && m_unknown15B8 == 0)
        return 0;
    return 1;
}

// 00152038 (run24 stub)
void blTeamManager::OnUnsuccessfulTeamCreation(blEvent* event)
{
    m_unknown15B8 = 0;
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback<blTeamManager>(0x1bbc, this,
        &blTeamManager::OnSuccessfulTeamCreation);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback<blTeamManager>(0x1bbd, this,
        &blTeamManager::OnUnsuccessfulTeamCreation);
    blPopup* popup = blSingleton<blPopup>::Instance();
    const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Couldn't create group", 0x81);
    popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
        "There was a error when creating the group. Please note: Team names are case sensitive and cannot contain "
        "spaces", 0x81));
    // the failure raises the success id
    ZFGroupEvent created(0x1bbc, nullptr);
    RaiseEvent(&created);
}

// 00151d54 (run24 stub)
void blTeamManager::CreateTeam(STeamCreationInfo* info)
{
    if (IsTeamsBusy() != 0)
        return;
    m_unknown15B8 = 1;
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    u32 membership = info->unknown0;
    u32 frontIcon = BlHash(info->unknown18);
    u32 frontColour = info->unknown11C;
    u32 backIcon = BlHash(info->unknown98);
    multiplayer->CreateGroup(info->name, membership, frontIcon, frontColour, backIcon, info->unknown118);
    blSingleton<ZFMultiplayer>::Instance()->AddEventCallback<blTeamManager>(0x1bbc,
        blSingleton<blTeamManager>::Instance(), &blTeamManager::OnSuccessfulTeamCreation, nullptr);
    blSingleton<ZFMultiplayer>::Instance()->AddEventCallback<blTeamManager>(0x1bbd,
        blSingleton<blTeamManager>::Instance(), &blTeamManager::OnUnsuccessfulTeamCreation, nullptr);
}

// 0029b464
const char* blTeamManager::GetTeamToken()
{
    return m_unknown15B4 == 0 ? m_save.token : "";
}

// 00151290: true when the team has a free slot after a joined member and the player may invite (an open team, or
// the player leads it).
int blTeamManager::CanInvitePlayers()
{
    if (m_teamsDisabled != 0)
        return 0;
    bool freeSlot = false;
    bool joined = false;
    for (u32 i = 0; i < 10; i++) {
        if (m_team.members[i].name[0] != 0 && m_team.members[i].unknown48 != 0)
            joined = true;
        else if (joined)
            freeSlot = true;
    }
    if (!freeSlot)
        return 0;
    if (m_team.unknown68 == 0 || m_team.unknown68 == 1)
        return 1;
    if (m_team.unknown68 == 2 &&
        BlHash(m_team.owner) == BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID()))
        return 1;
    return 0;
}

// 00151388: a player not already in the team.
int blTeamManager::CanInvitePlayer(const ZFMultiplayer::SMPPlayerData* player)
{
    if (m_teamsDisabled != 0)
        return 0;
    if (player == nullptr)
        return 0;
    if (player->unknown74 != 0)
        return 0;
    u32 hash = BlHash(player->uuid);
    for (u32 i = 0; i < 10; i++) {
        if (BlHash(m_team.members[i].name) == hash)
            return 0;
    }
    return 1;
}

// 00150d08
int blTeamManager::CachePlayer(const ZFMultiplayer::SMPPlayerData& player)
{
    u32 hash = BlHash(player.uuid);
    bool member = false;
    for (u32 i = 0; i < 10; i++) {
        if (BlHash(m_team.members[i].name) == hash)
            member = true;
    }
    if (!member)
        return 0;
    for (u32 i = 0; i < m_numCachedTeamPlayers; i++) {
        if (BlHash(m_cachedTeamPlayers[i].uuid) == hash) {
            m_cachedTeamPlayers.RemoveAt(i);
            memcpy(&m_cachedTeamPlayers[m_numCachedTeamPlayers - 1], &player, sizeof(player));
            return 1;
        }
    }
    if (m_numCachedTeamPlayers < 10) {
        memcpy(&m_cachedTeamPlayers[m_numCachedTeamPlayers++], &player, sizeof(player));
    } else {
        m_cachedTeamPlayers.RemoveAt(0);
        memcpy(&m_cachedTeamPlayers[9], &player, sizeof(player));
    }
    return 1;
}

// 0014e0b4
void blTeamManager::OnConflictedSaveData(blEvent* event)
{
}

// 00150c3c: the team's own ranking arrived.
void blTeamManager::RankReady(blEvent* event)
{
    ZFEventManager::SGroupRanking ranking;
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    if (event->m_pUserData == nullptr)
        return;
    memcpy(&ranking, event->m_pUserData, sizeof(ranking));
    if (BlHash(ranking.name) == BlHash(m_team.name)) {
        multiplayer->RemoveEventCallback<blTeamManager>(0x1b5b, this, &blTeamManager::RankReady);
        memcpy(&m_teamRanking, &ranking, sizeof(ranking));
    }
}

// 001514ac
void blTeamManager::OnGroupInfoNotFound(blEvent* event)
{
    char text[0x100];
    if (event == nullptr || event->m_pUserData == nullptr ||
        BlHash(m_team.name) != BlHash((const char*)event->m_pUserData))
        return;
    BlStrPrintf(__FILE__, __LINE__, text, 0x100, "You have been removed from %s, because it no longer exists",
        m_save.name);
    blPopup* popup = blSingleton<blPopup>::Instance();
    const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Removed from team", 0x81);
    popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81));
    m_unknown15B4 = 0;
    BlMemZero(&m_team, sizeof(m_team));
    BlMemZero(&m_save, sizeof(m_save));
    ZFGroupEvent removed(0x1bc3, nullptr);
    RaiseEvent(&removed);
}

// 001515dc
void blTeamManager::OnGroupInfoUpdated(blEvent* event)
{
    char text[0x100];
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    if (event == nullptr)
        return;
    ZFGroupEvent* groupEvent = static_cast<ZFGroupEvent*>(event);
    if (groupEvent == nullptr)
        return;
    if (blSingleton<EpisodeManager>::Instance() == nullptr ||
        blSingleton<EpisodeManager>::Instance()->GetPlayer() == nullptr)
        return;
    ZFEventManager::SEvent* active = blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
    if (active == nullptr)
        active = blSingleton<ZFEventManager>::Instance()->GetMostRecentEvent();
    ZFMultiplayer::SGroup* group = (ZFMultiplayer::SGroup*)groupEvent->m_pUserData;
    if (BlHash(group->name) != BlHash(m_save.name))
        return;
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bc2, this, &blTeamManager::OnGroupInfoUpdated);
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bc3, this, &blTeamManager::OnGroupInfoNotFound);
    memcpy(&m_team, group, sizeof(m_team));
    u32 me = BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
    bool member = false;
    for (u32 i = 0; i < 10; i++) {
        if (BlHash(m_team.members[i].name) == me)
            member = true;
        if (m_team.members[i].unknown48 != 0) {
            multiplayer->GetCharacterSummary("", m_team.members[i].name);
            if (active != nullptr) {
                BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%u", active->id);
                multiplayer->GetEventRankForPlayer(m_team.members[i].name, text);
            }
        }
    }
    if (!member) {
        BlStrPrintf(__FILE__, __LINE__, text, 0x100, "You have been removed from %s", m_save.name);
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Removed from team", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81));
        m_unknown15B4 = 0;
        BlMemZero(&m_team, sizeof(m_team));
        BlMemZero(&m_save, sizeof(m_save));
    }
    ZFGroupEvent updated(0x1bc2, nullptr);
    RaiseEvent(&updated);
}

// 00151908: copies the joined group and saves its name and token.
void blTeamManager::JoinGroupCallback(blEvent* event)
{
    ZFMultiplayer::SGroup group;
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    m_unknown15B0 = 0;
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bbf, this, &blTeamManager::JoinGroupCallback);
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bc0, this, &blTeamManager::JoinGroupCallback);
    if (event->m_type == 0x1bbf) {
        memcpy(&group, event->m_pUserData, sizeof(group));
        memcpy(&m_team, &group, sizeof(group));
        BlStrCpy(m_save.name, group.name, 0x20);
        BlStrCpy(m_save.token, group.token, 0x20);
        ZFGroupEvent updated(0x1bc2, nullptr);
        RaiseEvent(&updated);
        blSingleton<EpisodeManager>::Instance()->ForceSave();
    } else if (event->m_type == 0x1bc0) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Can't Join Group", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
                                      "There was a problem joining the group.", 0x81));
    }
}

// 00151ae4
void blTeamManager::KickPlayerCallback(blEvent* event)
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bc6, this, &blTeamManager::KickPlayerCallback);
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bc7, this, &blTeamManager::KickPlayerCallback);
    if (event->m_type == 0x1bc6) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Not Kicked", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
                                      "%player_name^ could not be kicked. Try again later.", 0x81));
    } else if (event->m_type == 0x1bc7) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Player Kicked", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
                                      "%player_name% has been removed from your team", 0x81));
    }
    RefreshTeamData(nullptr);
}

// 00151c0c
void blTeamManager::LeaveGroupCallback(blEvent* event)
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bc8, this, &blTeamManager::LeaveGroupCallback);
    multiplayer->RemoveEventCallback<blTeamManager>(0x1bc9, this, &blTeamManager::LeaveGroupCallback);
    m_unknown15B4 = 0;
    if (event->m_type == 0x1bc9) {
        BlMemZero(&m_save, sizeof(m_save));
        BlMemZero(&m_team, sizeof(m_team));
        ZFGroupEvent updated(0x1bc2, nullptr);
        RaiseEvent(&updated);
        blSingleton<EpisodeManager>::Instance()->ForceSave();
    } else if (event->m_type == 0x1bc8) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Team not left", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
                                      "You did not leave your current team.", 0x81));
        ZFGroupEvent updated(0x1bc2, nullptr);
        RaiseEvent(&updated);
    }
}

// 00151e68: keeps the new group and saves its name in the team data and the player's save.
void blTeamManager::OnSuccessfulTeamCreation(blEvent* event)
{
    ZFMultiplayer::SGroup group;
    m_unknown15B8 = 0;
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback<blTeamManager>(0x1bbc, this,
        &blTeamManager::OnSuccessfulTeamCreation);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback<blTeamManager>(0x1bbd, this,
        &blTeamManager::OnUnsuccessfulTeamCreation);
    memcpy(&group, event->m_pUserData, sizeof(group));
    BlStrCpy((char*)blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->unknown31C9C, group.name,
        0x20);
    memcpy(&m_team, &group, sizeof(group));
    BlStrCpy(m_save.name, group.name, 0x20);
    BlStrCpy(m_save.token, group.token, 0x28);
    m_unknown4B0 = 0;
    RefreshTeamData(nullptr);
    ZFGroupEvent created(0x1bbc, nullptr);
    RaiseEvent(&created);
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}
