// multiplayer (zf_multiplayer.cpp). only what other objects use so far.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_mutablearray.h"
#include "libjson.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_eventhandler.h"
#include "zf_eventmanager.h"
#include "character_base.h"

// the friend being helped. only used members.
struct SHelpFriendSaveData {
    char uuid[0x20];                           // 0x000
    char id[0x28];                             // 0x020
    int valid;                                 // 0x048
    u8 m_pad4c[0x8];
    char name[0x24];                           // 0x054
    CharacterBase::SCustomization customization; // 0x078
    u32 weapon;                                // 0x0ec
    u8 m_padF0[0x10];
    u32 level;                                 // 0x100
    u32 attributes[4];                         // 0x104: attributes 11 to 14
    u8 m_pad114[0x80];
};
CHECK_SIZE(SHelpFriendSaveData, 0x194);

// a friend's data. only used members; the available list's entries hash +0x20, the friend list's +0x0.
struct SFriendData {
    char id[0x20]; // 0x0
    char name[0x20]; // 0x20: size not known
};

// run31: a friend's loot entry (GenerateLootItemForFriend). ARM size 0x48.
struct blHttpResponseInfo;
struct blWebRequestUserData;

namespace zamf {
struct SFriendLootEntry {
    char items[0x40]; // 0x00: item names split by ';'
    u32 count;        // 0x40
    s32 chance;       // 0x44: percent
};
// the rewards for one friend level; only the entries are known (they start at +4).
struct SFriendReward {
    u32 unknown0;                 // 0x00
    SFriendLootEntry entries[4];  // 0x04
};
}

// run35: the events the multiplayer raises; the data rides in the user data slot.
class ZFDataReadyEvent : public blEvent {
public:
    // 002fa810
    ZFDataReadyEvent(u32 type, void* data)
    {
        m_type = type;
        m_pUserData = data;
    }
};

class ZFGroupEvent : public blEvent {
public:
    // 0014e050
    ZFGroupEvent(u32 type, void* data)
    {
        m_type = type;
        m_pUserData = data;
    }
};

class ZFMultiplayer : public blSingleton<ZFMultiplayer>, public blEventHandler<8> {
public:
    // a cached multiplayer player (the same layout as SHelpFriendSaveData). ARM size 0x194.
    // run22 (moved from todo_hud.h in run34): the used members.
    struct SMPPlayerData {
        char name[0x20];                              // 0x0: hashed to match the selected plate (the GC id)
        char uuid[0x28];                              // 0x20: the network id
        int valid;                                    // 0x48: 1 once the character data arrived
        u32 updateTime;                               // 0x4c: ms when it arrived
        u32 uuidHash;                                 // 0x50
        char displayName[0x20];                       // 0x54: shown on the more info plate
        int unknown74;                                // 0x74: not invitable while set (weak)
        CharacterBase::SCustomization customization;  // 0x78
        u32 weapon;                                   // 0xec: the equipped weapon
        u32 episode;                                  // 0xf0
        u32 location;                                 // 0xf4
        u32 kills;                                    // 0xf8
        u32 itemsUsed;                                // 0xfc
        int available;                                // 0x100: the level; shown in the friends tab when set
        u32 skills[4];                                // 0x104: attack, energy, health, luck
        char greeting[0x80];                          // 0x114
    };
    const char* GetLastMessageFromUUID();
    void SetTextMessageDestination(u32 uuidHash);
    void SendNetworkMessage(u32 type, const char* uuid, u32 unknown);
    const SMPPlayerData* GetFriendDataByUUIDHash(u32 uuidHash);
    void UpdateHelpFriendSaveData(const SMPPlayerData* data);
    void KeyboardDismissed(blEvent* event);
    ZFMultiplayer();
    void SendCharacterState(blEvent* event);
    void GetEventRankForPlayer(const char* player, const char* event);
    void SendEventScoresForPlayer(const char* player, blMutableArray<ZFEventManager::SEventRanking>& scores,
        const char* team);
    void Init();
    SHelpFriendSaveData* GetHelpFriendSaveData();
    static u32 kFriendUpdateTimerID;              // run35
    static u32 kCharacterUpdateTimerID;           // run35
    static u32 kFriendHelpRequestCooldownGroupID; // 00411028
    u32 NumAvailableFriends();
    zamf::SFriendReward* GetFriendRewardForLevel(u32 level); // run31
    SHelpFriendSaveData* GetCachedPlayer(u32 player);
    SFriendData* GetAvailableFriendData(u32 index);
    SFriendData* GetFriendData(u32 index);
    // run34: a group member (was SGroup::SMember). ARM size 0x50.
    struct SGroupMember {
        char token[0x20]; // 0x00
        char name[0x28];  // 0x20: the uuid, empty for a free slot
        int unknown48;    // 0x48: the join time; set for a joined member
        u32 score;        // 0x4c
    };
    // run23: a group (team) as the team data holds it; contents not known yet.
    // run24: the used members of a group (moved here from todo_hud.h in run27). ARM size 0x3a4.
    struct SGroup {
        char token[0x20]; // 0x00 (run35)
        char name[0x20]; // 0x20: size not known
        union {
            char owner[0x28]; // 0x40: the leader's uuid (0x28 copied in ParseGroupJSON)
            struct {
                u8 m_pad40[0x10];
                u32 hash; // 0x50 (weak: inside the owner)
            };
        };
        int unknown68;   // 0x68: membership: 0 open, 1 invite, 2 closed
        u8 m_pad6C[0x4];
        u32 score;       // 0x70: shown on a searched team's plate
        u32 iconFront;   // 0x74: the team icon's front sprite hash
        u32 iconBack;    // 0x78: the team icon's back sprite hash
        u32 frontColour; // 0x7c
        u32 backColour;  // 0x80
        SGroupMember members[10]; // 0x84
    };
    void GetCharacterSummariesWithGroup(SGroup& group);
    void RandomGroupSet(u32 minMembers, u32 maxMembers, u32 count);
    // run24: 0x3a4 bytes are copied out of it.
    SGroup* GetCachedGroup(const char* id);
    // run35
    int CacheRankedGroup(SGroup& group);   // 00300fcc
    int CacheRandomGroup(SGroup& group);   // 00301128
    int CacheSearchedGroup(SGroup& group); // 00301288
    void ProcessCharacterJSONNode(JSONNODE* json, SMPPlayerData* data); // 0030015c
    int CachePlayer(SMPPlayerData& data);       // 003013b0
    int CacheRankedPlayer(SMPPlayerData& data); // 00301a3c
    // membership: 0 open, 1 invite, 2 closed.
    void ProcessHelpMessage(JSONNODE* json, u32 type, u32 unused);                   // 002ff954
    void ProcessGiftMessage(JSONNODE* json, u32 type, u32 sender, const char* text); // 002ffb4c
    void CreateGroup(const char* group, u32 membership, u32 frontIcon, u32 frontColour, u32 backIcon,
        u32 backColour); // 00301c3c
    SMPPlayerData* GetCachedPlayer(const char* uuid);
    u32 GetNumCachedSearchGroups(); // 0029b3d4
    void GetCharacterSummary(const char* unknown, const char* uuid);
    void GroupInfoSingle(const char* group, const char* category);
    void GroupInfoMultiple(blMutableArray<const char*>& groups);
    // run25
    void InvitePlayerToGroup(const char* player, const char* group, const char* token); // 00301b64
    void GetGroupRankForEvent(const char* group, const char* event); // 00304220
    // run26
    void GetUUIDRankingsForEvent(const char* event, blMutableArray<const char*>& players); // 00303efc
    void GetRankingsRange(const char* event, const char* start, const char* count); // 003040c4
    void GetGroupRankings(const char* event, const char* start, const char* count); // 0030429c
    // 0029b3e8
    blGuardedArray<SGroup, 10>* GetCachedSearchGroups() { return &m_cachedSearchGroups; }

    // run29
    u32 GetNumCachedRandomGroups(); // 0029b3c0
    // 0029b3fc
    blGuardedArray<SGroup, 10>* GetCachedRandomGroups() { return &m_cachedRandomGroups; }

    // run34
    // the key/value arguments of an api command (up to 4).
    struct SMPArgumentStruct {
        const char* keys[4];   // 0x00
        const char* values[4]; // 0x10
        u32 count;             // 0x20
    };
    ~ZFMultiplayer();
    void ProcessNetworkMessage(u32 type, void* data, const char* from);
    static int ProcessCallbackError(blHttpResponseInfo& response);
    // run35
    static blErrorCode ParseGroupJSON(JSONNODE* json, SGroup& group); // 00300604
    static void AddArgumentKeyValuePair(SMPArgumentStruct& arguments, const char* key, const char* value);
    u32 EncodeMessageType(u32 type, u32 subType);
    blErrorCode DecodeMessageType(u32 message, u32* type, u32* subType);
    void SetWalkieFriendName(const char* name);
    JSONNODE* CreateTextMessage(const char* text);
    JSONNODE* CreateHelpMessage(u32 type);
    JSONNODE* CreateSafehouseMessage(u32 type);
    static JSONNODE* CreateQuestMessage();
    JSONNODE* CreateGiftMessage(u32 type);
    JSONNODE* CreateRequestMessage(u32 player, u32 type);
    JSONNODE* CreateInviteMessage(const char* group, u32 type);
    static u32 CheckHTTPResponseError(u32 status);
    void UpdateFriendData(blEvent* event);
    void UpdateNetMessages(blEvent* event);
    void FetchTeamRankings(blEvent* event);
    void FetchTeamAppearances(blEvent* event);
    void SeedFriendData();
    void BetterGetCharacterSummariesWithArray(blMutableArray<const char*>& uuids,
        void (*callback)(blHttpResponseInfo&, blWebRequestUserData*));
    void GetEventGroupData(const ZFEventManager::SEvent* event);
    void SendCharacterSummary();
    static u32 CheckHTTPBodyError(const char* body);
    void KickPlayer(const char* group, const char* token, const char* player);
    const char* GetFriendGreetingMessage(u32 uuidHash, const char* fallback);
    static void FormatAPICommand(char* buffer, u32 size, u32 command, const char* arg1, const char* arg2,
        const char* arg3, const char* arg4);
    void GetMyGroupRankForEvent(const char* event);
    void ProcessQuestMessage(void* data, u32 type, u32 unused);
    void ProcessTeamInvniteMessage(void* data, u32 size, const char* sender);
    void GroupDataReady(blEvent* event);
    void JoinGroup(const char* group);
    void ProcessTextMessage(void* data, u32 size, u32 unused);
    static blErrorCode ParseGroupMemberJSON(void* json, SGroupMember& member);
    void GetSummariesFromAccount(const char* account);
    void GetCharacterSummariesWithArray(blGuardedArray<const char*, 5> uuids, u32 count,
        void (*callback)(blHttpResponseInfo&, blWebRequestUserData*));
    void LeaveGroup(const char* group, const char* token);
    static void FormatAPICommandArguments(char* buffer, u32 size, const SMPArgumentStruct& arguments);
    static const char* kAPIRequestFormat_Param0;  // 003fead8
    static const char* kAPIRequestFormat_Param1;
    static const char* kAPIRequestFormat_Param2;
    static const char* kAPIRequestFormat_Param3;
    static const char* kAPIRequestFormat_Param4;
    static const char* kAPIInviteFormat_Param22;  // 003feaec
    static const char* kAPIInviteFormat_Param21;
    static const char* kAPICommands[14];          // 003feaf4
    static const char* kHTTPStatusErrors[5];      // 003feb2c
    static const char* kNetMessageType_Names[5];         // 003feb40
    static const char* kHelpMessageType_Names[7];        // 003feb54
    static const char* kGiftMessageType_Names[3];        // 003feb70
    static const char* kInviteMessageType_Names[3];      // 003feb7c
    static const char* kRequestMessageType_Names[3];     // 003feb88
    static const char* kSafehouseMessageType_Names[1];   // 003feb94
    static const char* kSharedQuestMessageType_Names[3]; // 003feb98
    static const char* kTextMessageType_Names[1];        // 003feba4
    static const char* kHelpType_Names[2];               // 003feba8
    u32 GetPendingHelpRequestType();
    void OnConflictingHelpQuestSaveData(blEvent* event);
    void ProcessTeamRequestMessage(void* data, u32 size, const char* sender);
    const SMPPlayerData* GetFriendDataByGCIDHash(u32 gcidHash);
    const SMPPlayerData* GetPlayerDataByUUIDHash(u32 uuidHash);
    SMPPlayerData* GetFriendDataByGCIDHashNonConst(u32 gcidHash);
    SMPPlayerData* GetFriendDataByUUIDHashNonConst(u32 uuidHash);
    SMPPlayerData* GetPlayerDataByUUIDHashNonConst(u32 uuidHash);
    void FriendCharacterUpdated(SMPPlayerData* data);
    CharacterBase::SCustomization* GetFriendCustomization(u32 index);
    CharacterBase::SCustomization* GetAvailableFriendCustomization(u32 index);
    void DeactivateMPUpdating();
    void ActivateMPUpdating();
    void SerializeInFriendLevels();
    void SetHelpFriendSaveData();

    blGuardedArray<char[40], 50> m_pendingSummaries; // 0xd8: accounts whose summaries were asked for
    u32 m_numCachedPlayers;                       // 0x8a8
    blGuardedArray<SMPPlayerData, 50> m_cachedPlayers; // 0x8ac
    u8 m_pad5794[0x80];
    u32 m_numCachedSearchGroups;                  // 0x5814
    blGuardedArray<SGroup, 10> m_cachedSearchGroups; // 0x5818
    u32 m_numCachedRandomGroups;                  // 0x7c80
    blGuardedArray<SGroup, 10> m_cachedRandomGroups; // 0x7c84
    u32 m_numRankedGroups;                        // 0xa0ec
    blGuardedArray<SGroup, 50> m_rankedGroups;    // 0xa0f0
    u8 m_pad156B8[0x40];
    u32 m_numRankedPlayers;                       // 0x156f8 (weak name)
    blGuardedArray<SMPPlayerData, 10> m_rankedPlayers; // 0x156fc
    blMutableArray<SMPPlayerData>* m_pFriends;    // 0x166c4
    char m_greeting[0x80];                        // 0x166c8: GetFriendGreetingMessage's result
    u32 m_textMessageDestination;                 // 0x16748
    char m_textMessage[0x80];                     // 0x1674c
    char m_lastMessageFromUUID[0x28];             // 0x167cc
    u32 m_pendingHelpRequestType;                 // 0x167f4
    void (ZFMultiplayer::*m_groupDataReady)(blEvent*); // 0x167f8
    SHelpFriendSaveData m_helpFriend;             // 0x16800
    blGuardedArray<zamf::SFriendReward, 30> m_friendRewards; // 0x16994
};
CHECK_SIZE(ZFMultiplayer::SMPPlayerData, 0x194);
CHECK_OFFSET(ZFMultiplayer, m_numCachedPlayers, 0x8a8);
CHECK_OFFSET(ZFMultiplayer, m_numCachedSearchGroups, 0x5814);
CHECK_OFFSET(ZFMultiplayer, m_numRankedPlayers, 0x156f8);
CHECK_OFFSET(ZFMultiplayer, m_rankedGroups, 0xa0f0);
CHECK_OFFSET(ZFMultiplayer, m_helpFriend, 0x16800);
CHECK_SIZE(ZFMultiplayer, 0x18bcc);
