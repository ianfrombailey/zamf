// teams (bl_teammanager.cpp). only what other objects use so far.
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_eventhandler.h"
#include "zf_multiplayer.h"

// run24: blPopup::STeamCreationInfo in the original (bl_popup.h is main's, move it there). ARM size 0x120.
struct STeamCreationInfo {
    u32 unknown0;         // 0x000
    char name[0x14];      // 0x004
    char unknown18[0x80]; // 0x018
    char unknown98[0x80]; // 0x098
    u32 unknown118;       // 0x118
    u32 unknown11C;       // 0x11c
};

class blTeamManager : public blSingleton<blTeamManager>, public blEventHandler<10> {
public:
    blTeamManager();
    void Init();
    ~blTeamManager();
    const char* GetTeamName();
    void LeaveTeam(int unknown);
    int IsOnTeam(u32 player);
    // 002e93e4
    int IsOnTeam(const char* player) { return IsOnTeam(BlHash(player)); }
    void RefreshTeamData(blEvent* event);
    // 00229534
    int IsTeamsDisabled() { return m_teamsDisabled; }

    void KickPlayer(u32 player); // run22
    void JoinTeam(const char* team); // run24
    int IsTeamsBusy();
    void OnUnsuccessfulTeamCreation(blEvent* event);
    void CreateTeam(STeamCreationInfo* info);
    const char* GetTeamToken(); // 0029b464 run25: +1588 while +15b4 is clear, else ""

    // run29
    int CanInvitePlayers();
    int CanInvitePlayer(const ZFMultiplayer::SMPPlayerData* player);
    // 0029b454
    ZFMultiplayer::SGroup* GetTeam() { return &m_team; }
    // 0029b490
    u32 GetTeamScore() { return m_teamRanking.score; }
    // 0029b4a4
    u32 GetTeamRank() { return m_teamRanking.rank; }

    // run34
    // 002fa838
    u32 GetNumCachedTeamPlayers() { return m_numCachedTeamPlayers; }
    // 002fa84c
    blGuardedArray<ZFMultiplayer::SMPPlayerData, 10>* GetCachedTeamPlayers() { return &m_cachedTeamPlayers; }

    // run35
    int CachePlayer(const ZFMultiplayer::SMPPlayerData& player); // 00150d08

    // run35: the saved team. ARM size 0xa8.
    struct TeamSaveData {
        char name[0x80];  // 0x00
        char token[0x28]; // 0x80
    };
    void OnConflictedSaveData(blEvent* event);
    void RankReady(blEvent* event);
    void OnGroupInfoNotFound(blEvent* event);
    void OnGroupInfoUpdated(blEvent* event);

    // run36
    void KickPlayer(const char* player);
    void JoinGroupCallback(blEvent* event);
    void KickPlayerCallback(blEvent* event);
    void LeaveGroupCallback(blEvent* event);
    void OnSuccessfulTeamCreation(blEvent* event);

    ZFMultiplayer::SGroup m_team; // +108
    u32 m_numCachedTeamPlayers;   // +4ac
    int m_unknown4B0;             // +4b0
    ZFEventManager::SGroupRanking m_teamRanking; // +4b4: score +538, rank +53c
    blGuardedArray<ZFMultiplayer::SMPPlayerData, 10> m_cachedTeamPlayers; // +540
    TeamSaveData m_save; // +1508
    int m_unknown15B0;   // +15b0: busy
    int m_unknown15B4;   // +15b4: no team name or token while set
    int m_unknown15B8;   // +15b8: busy
    int m_teamsDisabled; // +15bc
};
CHECK_OFFSET(blTeamManager, m_team, 0x108);
CHECK_OFFSET(blTeamManager, m_cachedTeamPlayers, 0x540);
CHECK_OFFSET(blTeamManager, m_teamsDisabled, 0x15bc);
CHECK_OFFSET(blTeamManager, m_save, 0x1508);
CHECK_OFFSET(blTeamManager, m_teamRanking, 0x4b4);
