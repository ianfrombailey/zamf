// multiplayer. stubs until the object is written.
#include "zf_multiplayer.h"

#include "Decomp.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"
#include "bl_http.h"
#include "bl_msg.h"
#include "bl_web.h"
#include "episode_manager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_serializationmanager.h"
#include "decorator_player.h"
#include "global.h"
#include "hud_element_types.h"
#include "todo_hud.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_keyboardmanager.h"
#include "bloo/bl_app.h"
#include "bl_teammanager.h"
#include "zf_charactercallbacks.h"
#include "zombie_game.h"
#include "bloo/bl_timer.h"
#include "event_hud.h"
#include "state_gameplay.h"
#include "loot_manager.h"
#include "zamf_utilities.h"

const char* ZFMultiplayer::kAPIRequestFormat_Param0 = "%s";
const char* ZFMultiplayer::kAPIRequestFormat_Param1 = "%s/%s";
const char* ZFMultiplayer::kAPIRequestFormat_Param2 = "%s/%s/%s";
const char* ZFMultiplayer::kAPIRequestFormat_Param3 = "%s/%s/%s/%s";
const char* ZFMultiplayer::kAPIRequestFormat_Param4 = "%s/%s/%s/%s/%s";
const char* ZFMultiplayer::kAPIInviteFormat_Param22 = "%s/%s/%s?token=%s&inviter=%s";
const char* ZFMultiplayer::kAPIInviteFormat_Param21 = "%s/%s/%s?token=%s";
const char* ZFMultiplayer::kAPICommands[14] = {"char_summary", "summaries", "acct", "score", "ranks_player",
    "ranks_range", "rank_set", "creategroup", "group_invite", "groups", "groups", "groupinfo", "group_score",
    "group_score_range"};
const char* ZFMultiplayer::kHTTPStatusErrors[5] = {"The request returned Success",
    ("The request failed a security check. This is typically a bad hash or bad/missing headers. A bad/missing/"
     "mismatched salt can also cause this error."),
    "The requested function was not found.", "There was something wrong with the data in the request body.",
    "The server encountered an unexpected condition which prevented it from fulfilling the request."};
const char* ZFMultiplayer::kNetMessageType_Names[5] = {"netmessage_text", "netmessage_help", "netmessage_gift",
    "netmessage_safehouse", "netmessage_quest"};
const char* ZFMultiplayer::kHelpMessageType_Names[7] = {"helpmessage_requesthealth", "helpmessage_requestammo",
    "helpmessage_requestenergy", "helpmessage_acceptedhealth", "helpmessage_acceptedammo",
    "helpmessage_acceptedenergy", "helpmessage_rejected"};
const char* ZFMultiplayer::kGiftMessageType_Names[3] = {"giftmessage_itemavailable", "giftmessage_goldavailable",
    "giftmessage_cashavailable"};
const char* ZFMultiplayer::kInviteMessageType_Names[3] = {"invitemessage_inviteSent", "invitemessage_inviteAccepted",
    "invitemessage_inviteRejected"};
const char* ZFMultiplayer::kRequestMessageType_Names[3] = {"requestmessage_requestrecieved",
    "requestmessage_requestaccepted", "requestmessage_requestrejected"};
const char* ZFMultiplayer::kSafehouseMessageType_Names[1] = {"safehousemessage_fullyfortified"};
const char* ZFMultiplayer::kSharedQuestMessageType_Names[3] = {"sharedquestmessage_startquest",
    "sharedquestmessage_updateprogress", "sharedquestmessage_completionstatus"};
const char* ZFMultiplayer::kTextMessageType_Names[1] = {"textmessage_message"};
const char* ZFMultiplayer::kHelpType_Names[2] = {"helpmessage_request", "helpmessage_accept"};

// 002fe804: hands a received message to the multiplayer.
void L_NetMessageCheckCallback(const blNetMessageDesc& message, u32 index, u32 count, void* context)
{
    if (count != 0)
        blSingleton<ZFMultiplayer>::Instance()->ProcessNetworkMessage(message.type, message.data, message.from);
}

// 002fe840
void L_NetMessageSendCallback(blNetMessageSentResult result, const char* body, void* context)
{
    switch (result) {
    case kBlNetMessageSentFailed:
        break;
    case kBlNetMessageSentRejected:
        break;
    case kBlNetMessageSentOK:
        break;
    }
}

// 002fe868: messages wait on the server while the game can't handle them.
blNetMessageTriageResult L_NetMessageTriageCallback(const blNetMessageDesc* message, const void* data, void* context)
{
    int canHandle = blSingleton<EpisodeManager>::Instance()->CanHandleMessage();
    if (canHandle != 0)
        return kBlNetMessageTriageKeep;
    if (canHandle == 0)
        return kBlNetMessageTriageLeave;
    return kBlNetMessageTriageDrop;
}

// 002fe8a0
void L_CommandCallback(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::ProcessCallbackError(response);
}

// 002fe8b8
ZFMultiplayer::ZFMultiplayer()
{
    // the original zeroes the whole object, vptr included; the host keeps the vptr.
    BlMemZero(reinterpret_cast<u8*>(this) + sizeof(void*), sizeof(*this) - sizeof(void*));
}

// 002fe908 (and the deleting destructor)
ZFMultiplayer::~ZFMultiplayer()
{
    DeactivateMPUpdating();
    if (m_pFriends != nullptr) {
        delete m_pFriends;
        m_pFriends = nullptr;
    }
}

// 002fe988
void ZFMultiplayer::Init()
{
    m_pFriends = nullptr;
    BlStrCpy(m_greeting, "", 0x80);
    BlMemZero(&m_textMessageDestination, 0x84);
    BlMemZero(&m_helpFriend, 0x194);
    BlStrCpy(m_lastMessageFromUUID, "", 0x28);
    m_pendingHelpRequestType = 0;
    m_pFriends = new blMutableArray<SMPPlayerData>();
    m_pFriends->EnsureCapacity(50);
    BlMemZero(&m_pendingSummaries, 400); // faithful: only the first 10
    SerializeInFriendLevels();
    SetHelpFriendSaveData();
    ActivateMPUpdating();
}

// 00300b50
SHelpFriendSaveData* ZFMultiplayer::GetHelpFriendSaveData()
{
    return &m_helpFriend;
}

// the class statics (00411028 the last), set up by this object's static init (00304dc0, _INIT_77 0030524c) after
// zamf_utilities.h's statics.
u32 ZFMultiplayer::kFriendUpdateTimerID = BlHash("refresh_friend_summaries_periodic");
u32 ZFMultiplayer::kCharacterUpdateTimerID = BlHash("refresh_character_data_periodic");
u32 ZFMultiplayer::kFriendHelpRequestCooldownGroupID = BlHash("friend_help");

// 002fed58: friends whose character data arrived.
u32 ZFMultiplayer::NumAvailableFriends()
{
    u32 count = 0;
    for (u32 i = 0; i < m_pFriends->GetNumItems(); i++) {
        if ((*m_pFriends)[i].valid == 1)
            count++;
    }
    return count;
}

// 00302d4c
SFriendData* ZFMultiplayer::GetAvailableFriendData(u32 index)
{
    u32 count = 0;
    if (index < NumAvailableFriends()) {
        for (u32 i = 0; i < m_pFriends->GetNumItems(); i++) {
            SMPPlayerData* data = &(*m_pFriends)[i];
            if (data->valid == 1) {
                if (index == count)
                    return reinterpret_cast<SFriendData*>(data);
                count++;
            }
        }
    }
    return nullptr;
}

// 00302dd8: faithful: the index is checked against the available count but indexes all friends.
SFriendData* ZFMultiplayer::GetFriendData(u32 index)
{
    if (index < NumAvailableFriends())
        return reinterpret_cast<SFriendData*>(&(*m_pFriends)[index]);
    return nullptr;
}

// 00304034
void ZFMultiplayer::GetEventRankForPlayer(const char* player, const char* event)
{
    char command[256];
    if (player != nullptr) {
        blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
        FormatAPICommand(command, 0x100, 4, event, player, nullptr, nullptr);
        network->SendWebRequest(command, kBlWebRequestGet, L_EventRankForPlayerCB, nullptr,
            "rsJisXV8e1NeP5aO57anImm5", nullptr);
    }
}

// ZFEventManager::GetLastScore 002fa7c0 and GetLastScoreTimeStamp 002fa7fc are zf_eventmanager.h inlines (main's
// header, not declared yet); these stand in for them until they are.
// 00303b68: the event scores (first of each event), the player's stats and the team.
void ZFMultiplayer::SendEventScoresForPlayer(const char* player,
    blMutableArray<ZFEventManager::SEventRanking>& scores, const char* team)
{
    char key[0x80];
    char command[256];
    if (player == nullptr || scores.GetNumItems() == 0)
        return;
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    FormatAPICommand(command, 0x100, 3, player, nullptr, nullptr, nullptr);
    network->OpenJNode("root");
    network->OpenJNode("scores");
    BlMemZero(key, 0x80);
    for (u32 i = 0; i < scores.GetNumItems(); i++) {
        ZFEventManager::SEventRanking* score = &scores[i];
        bool seen = false;
        for (u32 j = 0; j < i; j++) {
            if (scores[j].eventID == scores[i].eventID)
                seen = true;
        }
        if (!seen) {
            BlStrPrintf(__FILE__, __LINE__, key, 0x80, "%u", score->eventID);
            network->PushJNode(key, score->score);
        }
    }
    network->CloseJNode();
    DPlayer* character = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (character != nullptr) {
        network->OpenJNode("playerdata");
        network->PushJNode("energy", character->GetAttributeValue(ICharacter::kAttributeEnergy));
        network->PushJNode("health", character->GetAttributeValue(ICharacter::kAttributeHealth));
        network->PushJNode("gold", *blSingleton<EpisodeManager>::Instance()->GetCurrentGold());
        network->PushJNode("cash", character->GetAttributeValue(ICharacter::kAttributeCash));
        network->PushJNode("bought_gold", character->GetSaveData()->boughtSkulls);
        network->PushJNode("bought_cash", character->GetSaveData()->boughtCash);
        bool last;
        if (blSingleton<ZFEventManager>::Instance()->GetLastScoreTimeStamp() == 0 ||
            blSingleton<ZFEventManager>::Instance()->GetLastScore() == 0)
            last = false;
        else
            last = true;
        if (last) {
            network->PushJNode("last_timestamp", blSingleton<ZFEventManager>::Instance()->GetLastScoreTimeStamp());
            network->PushJNode("prev_score", blSingleton<ZFEventManager>::Instance()->GetLastScore());
        }
        network->CloseJNode();
    }
    if (team != nullptr && team[0] != '\0')
        network->PushJNode("group", team);
    network->CloseJNode();
    network->SendWebRequest(command, kBlWebRequestPost, L_EventScoresCB, nullptr, "KsPjvA4epfvuJlrV68nH4MRO9BE",
        nullptr);
}

// 003014f8
SHelpFriendSaveData* ZFMultiplayer::GetCachedPlayer(u32 player)
{
    // the same layout; the original returns the player data itself.
    if (GetFriendDataByUUIDHash(player) != nullptr)
        return reinterpret_cast<SHelpFriendSaveData*>(const_cast<SMPPlayerData*>(GetFriendDataByUUIDHash(player)));
    for (u32 i = 0; i < m_numRankedPlayers; i++) {
        if (BlHash(m_rankedPlayers[i].uuid) == player || m_rankedPlayers[i].uuidHash == player)
            return reinterpret_cast<SHelpFriendSaveData*>(&m_rankedPlayers[i]);
    }
    for (u32 i = 0; i < m_numCachedPlayers; i++) {
        if (BlHash(m_cachedPlayers[i].uuid) == player || m_cachedPlayers[i].uuidHash == player)
            return reinterpret_cast<SHelpFriendSaveData*>(&m_cachedPlayers[i]);
    }
    blGuardedArray<SMPPlayerData, 10>* team = blSingleton<blTeamManager>::Instance()->GetCachedTeamPlayers();
    for (u32 i = 0; i < 10; i++) {
        if (BlHash((*team)[i].uuid) == player || (*team)[i].uuidHash == player)
            return reinterpret_cast<SHelpFriendSaveData*>(&(*team)[i]);
    }
    return nullptr;
}

// 00302994
void ZFMultiplayer::SendCharacterState(blEvent* event)
{
    SendCharacterSummary();
    blSingleton<ZFEventManager>::Instance()->SendLocalEventScores();
    blSingleton<blTimer>::Instance()->RemoveDelay<ZFMultiplayer>(this, &ZFMultiplayer::SendCharacterState, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(20000, this, &ZFMultiplayer::SendCharacterState,
        nullptr, 0);
}

// 00300fa4
const char* ZFMultiplayer::GetLastMessageFromUUID()
{
    return m_lastMessageFromUUID;
}

// 00300f44
void ZFMultiplayer::SetTextMessageDestination(u32 uuidHash)
{
    m_textMessageDestination = uuidHash;
}

// 002ff298
void ZFMultiplayer::SendNetworkMessage(u32 type, const char* uuid, u32 subType)
{
    JSONNODE* created = nullptr;
    switch (type) {
    case 0:
        created = CreateTextMessage(m_textMessage);
        break;
    case 1:
        created = CreateHelpMessage(subType);
        break;
    case 2:
        created = CreateGiftMessage(subType);
        break;
    case 3:
        created = CreateQuestMessage();
        break;
    case 4:
        created = CreateInviteMessage("", subType);
        // faithful: falls into the request message, which replaces the invite.
    case 5:
        created = CreateRequestMessage(0, subType);
        break;
    }
    JSONNODE* message = nullptr;
    if (created != nullptr)
        message = created;
    blPopup* popup = blSingleton<blPopup>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (message == nullptr)
        return;
    u32 encoded = EncodeMessageType(type, subType);
    if (blSingleton<blNetworkManager>::Instance()->SendMessage(encoded, uuid, message, L_NetMessageSendCallback) == 0)
        return;
    strings->RemoveString(BlHash("friendname"));
    strings->AddString(BlHash("friendname"), "your friend", 0);
    const SMPPlayerData* data = GetFriendDataByUUIDHash(BlHash(uuid));
    if (data != nullptr) {
        const char* name = data->displayName;
        if (name != nullptr && BlStrLen(name) != 0) {
            strings->RemoveString(BlHash("friendname"));
            strings->AddString(BlHash("friendname"), name, 0);
        }
    }
    if (type == 0) {
        popup->ShowOKPopup(strings->GetString(BlHash("multi_textmsg_title")),
            strings->GetString(BlHash("multi_textmsg_body")));
    } else if (type == 1) {
        if (subType == 0)
            popup->ShowOKPopup(strings->GetString(BlHash("multi_helpmsg_title")),
                strings->GetString(BlHash("multi_helpmsg_body")));
    }
}

// 00302f18
const ZFMultiplayer::SMPPlayerData* ZFMultiplayer::GetFriendDataByUUIDHash(u32 uuidHash)
{
    return GetFriendDataByUUIDHashNonConst(uuidHash);
}

// 00300af8: keeps the friend who helps as the help friend.
void ZFMultiplayer::UpdateHelpFriendSaveData(const SMPPlayerData* data)
{
    if (data != nullptr && data->valid != 0) {
        BlMemZero(&m_helpFriend, 0x194);
        BlMemCpy(&m_helpFriend, data, 0x194);
        blSingleton<EpisodeManager>::Instance()->ForceSave();
    }
}

// 00302a20: sends the typed text to the chosen friend.
void ZFMultiplayer::KeyboardDismissed(blEvent* event)
{
    const char* text = blSingleton<blKeyboardManager>::Instance()->GetLastKeyboardText();
    if (reinterpret_cast<intptr_t>(event->m_pUserData) != -1) {
        BlStrCpy(m_textMessage, text, 0x80);
        if (BlStrLen(m_textMessage) != 0) {
            const SMPPlayerData* data =
                blSingleton<ZFMultiplayer>::Instance()->GetFriendDataByUUIDHash(m_textMessageDestination);
            if (data != nullptr) {
                blSingleton<ZFMultiplayer>::Instance()->SendNetworkMessage(0, data->uuid, 0);
                BlMemZero(m_textMessage, 0x80);
                m_textMessageDestination = 0;
            }
        }
        GetApp()->RemoveEventCallback<ZFMultiplayer>(kBlEventKeyboardDismissed, this,
            &ZFMultiplayer::KeyboardDismissed);
    }
    // port: the mac draws no keyboard, so closing the message popup (send or cancel) hides it too. on a phone
    // only enter did, and send message stayed dead until then.
    blKeyboardManager* keyboard = blSingleton<blKeyboardManager>::Instance();
    if (keyboard->IsKeyboardShowing() != 0)
        keyboard->HideKeyboard();
}

// 00303288
void ZFMultiplayer::GetCharacterSummariesWithGroup(SGroup& group)
{
    for (u32 i = 0; i < 10; i++) {
        if (group.members[i].name[0] != '\0')
            GetSummariesFromAccount(group.members[i].name);
    }
}

// 00302314
void ZFMultiplayer::RandomGroupSet(u32 minMembers, u32 maxMembers, u32 count)
{
    char command[256];
    SMPArgumentStruct arguments;
    char minText[32];
    char maxText[32];
    char countText[32];
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    FormatAPICommand(command, 0x100, 10, nullptr, nullptr, nullptr, nullptr);
    BlMemZero(&arguments, sizeof(arguments));
    BlStrPrintf(__FILE__, __LINE__, minText, 0x20, "%u", minMembers);
    BlStrPrintf(__FILE__, __LINE__, maxText, 0x20, "%u", maxMembers);
    BlStrPrintf(__FILE__, __LINE__, countText, 0x20, "%u", count);
    AddArgumentKeyValuePair(arguments, "min_members", minText);
    AddArgumentKeyValuePair(arguments, "max_members", maxText);
    AddArgumentKeyValuePair(arguments, "count", countText);
    FormatAPICommandArguments(command, 0x100, arguments);
    network->SendWebRequest(command, kBlWebRequestGet, L_RandomGroupSetCB, nullptr, nullptr, nullptr);
}

// 003018dc (run24 stub)
ZFMultiplayer::SGroup* ZFMultiplayer::GetCachedGroup(const char* id)
{
    for (u32 i = 0; i < m_numCachedRandomGroups; i++) {
        if (BlHash(m_cachedRandomGroups[i].name) == BlHash(id))
            return &m_cachedRandomGroups[i];
    }
    for (u32 i = 0; i < m_numCachedSearchGroups; i++) {
        if (BlHash(m_cachedSearchGroups[i].name) == BlHash(id))
            return &m_cachedSearchGroups[i];
    }
    for (u32 i = 0; i < m_numRankedGroups; i++) {
        if (BlHash(m_rankedGroups[i].name) == BlHash(id))
            return &m_rankedGroups[i];
    }
    return nullptr;
}

// 003016b4: friends, ranked players, cached players, then the team's players.
ZFMultiplayer::SMPPlayerData* ZFMultiplayer::GetCachedPlayer(const char* uuid)
{
    u32 hash = BlHash(uuid);
    for (u32 i = 0; i < m_pFriends->GetNumItems(); i++) {
        if (BlHash((*m_pFriends)[i].uuid) == hash || (*m_pFriends)[i].uuidHash == hash)
            return &(*m_pFriends)[i];
    }
    for (u32 i = 0; i < m_numRankedPlayers; i++) {
        if (BlHash(m_rankedPlayers[i].uuid) == hash || m_rankedPlayers[i].uuidHash == hash)
            return &m_rankedPlayers[i];
    }
    for (u32 i = 0; i < m_numCachedPlayers; i++) {
        if (BlHash(m_cachedPlayers[i].uuid) == hash || m_cachedPlayers[i].uuidHash == hash)
            return &m_cachedPlayers[i];
    }
    blGuardedArray<SMPPlayerData, 10>* team = blSingleton<blTeamManager>::Instance()->GetCachedTeamPlayers();
    for (u32 i = 0; i < 10; i++) {
        if (BlHash((*team)[i].uuid) == hash || (*team)[i].uuidHash == hash)
            return &(*team)[i];
    }
    return nullptr;
}

// 00303018: asks for a player's summary unless they are cached (same as GetSummariesFromAccount otherwise).
void ZFMultiplayer::GetCharacterSummary(const char* unknown, const char* uuid)
{
    char command[256];
    char* context = nullptr;
    u32 hash = BlHash(uuid);
    for (u32 i = 0; i < m_numCachedPlayers; i++) {
        if (BlHash(m_cachedPlayers[i].uuid) == hash)
            return;
    }
    for (u32 i = 0; i < 50; i++) {
        if (m_pendingSummaries[i][0] == '\0') {
            BlStrCpy(m_pendingSummaries[i], uuid, 0x28);
            context = m_pendingSummaries[i];
            break;
        }
    }
    FormatAPICommand(command, 0x100, 0, uuid, nullptr, nullptr, nullptr);
    blSingleton<blNetworkManager>::Instance()->SendWebRequest(command, kBlWebRequestGet, L_SummariesFromAccountCB,
        nullptr, "Q)2o=N#~+b&&jm(D!vC_zb#zK", context);
}

// 003020e0
void ZFMultiplayer::GroupInfoSingle(const char* group, const char* category)
{
    char command[256];
    SMPArgumentStruct arguments;
    if (group != nullptr && BlStrLen(group) != 0) {
        blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
        FormatAPICommand(command, 0x100, 11, group, nullptr, nullptr, nullptr);
        if (category != nullptr) {
            BlMemZero(&arguments, sizeof(arguments));
            AddArgumentKeyValuePair(arguments, "group_cat", category);
            FormatAPICommandArguments(command, 0x100, arguments);
        }
        network->SendWebRequest(command, kBlWebRequestGet, L_GroupInfoSingleCB, nullptr, "umXsp6IiSJaXkzfD6gWVr",
            nullptr);
    }
}

// 003021c0: posts {"groups": [{"group": ...}]} to groupinfo.
void ZFMultiplayer::GroupInfoMultiple(blMutableArray<const char*>& groups)
{
    char command[256];
    if (groups.GetNumItems() != 0) {
        blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
        network->OpenJNode("root");
        JSONNODE* array = json_new(JSON_ARRAY);
        json_set_name(array, "groups");
        for (u32 i = 0; i < groups.GetNumItems(); i++) {
            if (groups[i] != nullptr)
                json_push_back(array, json_new_a("group", groups[i]));
        }
        network->PushJArray(array);
        network->CloseJNode();
        FormatAPICommand(command, 0x100, 11, nullptr, nullptr, nullptr, nullptr);
        network->SendWebRequest(command, kBlWebRequestPost, L_GroupInfoMultipleCB, nullptr, "umXsp6IiSJaXkzfD6gWVr",
            nullptr);
    }
}

// 0029b3d4
u32 ZFMultiplayer::GetNumCachedSearchGroups()
{
    return m_numCachedSearchGroups;
}

// 0029b3c0
u32 ZFMultiplayer::GetNumCachedRandomGroups()
{
    return m_numCachedRandomGroups;
}

// 00304220
void ZFMultiplayer::GetGroupRankForEvent(const char* group, const char* event)
{
    char command[256];
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    FormatAPICommand(command, 0x100, 12, event, group, nullptr, nullptr);
    network->SendWebRequest(command, kBlWebRequestGet, L_GroupRankForEventCB, nullptr, nullptr, nullptr);
}

// 00301b64
void ZFMultiplayer::InvitePlayerToGroup(const char* player, const char* group, const char* token)
{
    char command[256];
    if (group != nullptr && player != nullptr && token != nullptr) {
        const char* uuid = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
        if (uuid == nullptr) {
            blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Error", "D_ No player UUID.");
        } else {
            blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
            FormatAPICommand(command, 0x100, 8, group, player, token, uuid);
            network->SendWebRequest(command, kBlWebRequestPost, L_InvitePlayerCB, nullptr, nullptr, nullptr);
        }
    }
}

// 00303efc: posts {"uuids": [...]} to ranks_player/<event>.
void ZFMultiplayer::GetUUIDRankingsForEvent(const char* event, blMutableArray<const char*>& players)
{
    char command[256];
    if (event != nullptr && players.GetNumItems() != 0) {
        blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
        FormatAPICommand(command, 0x100, 6, event, nullptr, nullptr, nullptr);
        network->OpenJNode("root");
        void* array = network->CreateJArray("uuids");
        for (u32 i = 0; i < players.GetNumItems(); i++)
            network->PushJArrayEntry(array, players[i]);
        network->PushJArray(array);
        network->CloseJNode();
        network->SendWebRequest(command, kBlWebRequestPost, L_UUIDRankingsCB, nullptr, "uOwhaInG7X3S1IBkaOZGV3xTK",
            nullptr);
    }
}

// 003040c4
void ZFMultiplayer::GetRankingsRange(const char* event, const char* start, const char* count)
{
    char command[256];
    SMPArgumentStruct arguments;
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    FormatAPICommand(command, 0x100, 5, event, nullptr, nullptr, nullptr);
    BlMemZero(&arguments, sizeof(arguments));
    AddArgumentKeyValuePair(arguments, "start", start);
    AddArgumentKeyValuePair(arguments, "count", count);
    FormatAPICommandArguments(command, 0x100, arguments);
    network->SendWebRequest(command, kBlWebRequestGet, L_RankingsRangeCB, nullptr, "GZDsROKM5C7DB1eitSbuAy",
        nullptr);
}

// 0030429c
void ZFMultiplayer::GetGroupRankings(const char* event, const char* start, const char* count)
{
    char command[256];
    SMPArgumentStruct arguments;
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    FormatAPICommand(command, 0x100, 13, event, nullptr, nullptr, nullptr);
    BlMemZero(&arguments, sizeof(arguments));
    AddArgumentKeyValuePair(arguments, "start", start);
    AddArgumentKeyValuePair(arguments, "count", count);
    FormatAPICommandArguments(command, 0x100, arguments);
    network->SendWebRequest(command, kBlWebRequestGet, L_GroupRankingsCB, nullptr, nullptr, nullptr);
}

// 00304198
void ZFMultiplayer::GetMyGroupRankForEvent(const char* event)
{
    char command[256];
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    FormatAPICommand(command, 0x100, 12, event, blSingleton<blTeamManager>::Instance()->GetTeamName(), nullptr,
        nullptr);
    network->SendWebRequest(command, kBlWebRequestGet, L_GroupRankForEventCB, nullptr, nullptr, nullptr);
}


// 002fee9c: levels 1 to 30.
zamf::SFriendReward* ZFMultiplayer::GetFriendRewardForLevel(u32 level)
{
    if (level > 30)
        return nullptr;
    if (level == 0)
        return nullptr;
    return &m_friendRewards[level - 1];
}

// 00300fb8
u32 ZFMultiplayer::GetPendingHelpRequestType()
{
    return m_pendingHelpRequestType;
}

// 00300b64
void ZFMultiplayer::OnConflictingHelpQuestSaveData(blEvent* event)
{
}

// 00300098
void ZFMultiplayer::ProcessTeamRequestMessage(void* data, u32 size, const char* sender)
{
}

// 00302e8c
const ZFMultiplayer::SMPPlayerData* ZFMultiplayer::GetFriendDataByGCIDHash(u32 gcidHash)
{
    return GetFriendDataByGCIDHashNonConst(gcidHash);
}

// 00302ffc
const ZFMultiplayer::SMPPlayerData* ZFMultiplayer::GetPlayerDataByUUIDHash(u32 uuidHash)
{
    return GetPlayerDataByUUIDHashNonConst(uuidHash);
}

// 00302500
void ZFMultiplayer::FriendCharacterUpdated(SMPPlayerData* data)
{
    data->valid = 1;
    data->updateTime = BlGetTimeInMs(0);
}

// 00302d04: faithful: the index is checked against the available count but indexes all friends.
CharacterBase::SCustomization* ZFMultiplayer::GetFriendCustomization(u32 index)
{
    if (index < NumAvailableFriends())
        return &(*m_pFriends)[index].customization;
    return nullptr;
}

// 00302c74
CharacterBase::SCustomization* ZFMultiplayer::GetAvailableFriendCustomization(u32 index)
{
    u32 count = 0;
    if (index < NumAvailableFriends()) {
        for (u32 i = 0; i < m_pFriends->GetNumItems(); i++) {
            SMPPlayerData* data = &(*m_pFriends)[i];
            if (data->valid == 1) {
                if (index == count)
                    return &data->customization;
                count++;
            }
        }
    }
    return nullptr;
}

// 00302e1c
ZFMultiplayer::SMPPlayerData* ZFMultiplayer::GetFriendDataByGCIDHashNonConst(u32 gcidHash)
{
    for (u32 i = 0; i < m_pFriends->GetNumItems(); i++) {
        SMPPlayerData* data = &(*m_pFriends)[i];
        if (BlHash(data->name) == gcidHash)
            return data;
    }
    return nullptr;
}

// 00302ea8
ZFMultiplayer::SMPPlayerData* ZFMultiplayer::GetFriendDataByUUIDHashNonConst(u32 uuidHash)
{
    for (u32 i = 0; i < m_pFriends->GetNumItems(); i++) {
        SMPPlayerData* data = &(*m_pFriends)[i];
        if (BlHash(data->uuid) == uuidHash)
            return data;
    }
    return nullptr;
}

// 00302f34: the cached players, then the ranked ones.
ZFMultiplayer::SMPPlayerData* ZFMultiplayer::GetPlayerDataByUUIDHashNonConst(u32 uuidHash)
{
    for (u32 i = 0; i < m_numCachedPlayers; i++) {
        SMPPlayerData* data = &m_cachedPlayers[i];
        if (BlHash(data->uuid) == uuidHash)
            return data;
    }
    for (u32 i = 0; i < m_numRankedPlayers; i++) {
        SMPPlayerData* data = &m_rankedPlayers[i];
        if (BlHash(data->uuid) == uuidHash)
            return data;
    }
    return nullptr;
}

// 002fec74
void ZFMultiplayer::DeactivateMPUpdating()
{
    blTimer* timer = blSingleton<blTimer>::Instance();
    timer->RemoveDelay<ZFMultiplayer>(this, &ZFMultiplayer::UpdateFriendData, nullptr);
    timer->RemoveDelay<ZFMultiplayer>(this, &ZFMultiplayer::UpdateNetMessages, nullptr);
    timer->RemoveDelay<ZFMultiplayer>(this, &ZFMultiplayer::SendCharacterState, nullptr);
    timer->RemoveDelay<ZFMultiplayer>(this, &ZFMultiplayer::FetchTeamRankings, nullptr);
    timer->RemoveDelay<ZFMultiplayer>(this, &ZFMultiplayer::FetchTeamAppearances, nullptr);
}

// 002feb54
void ZFMultiplayer::ActivateMPUpdating()
{
    blTimer* timer = blSingleton<blTimer>::Instance();
    SeedFriendData();
    timer->AddDelay<ZFMultiplayer>(20000, this, &ZFMultiplayer::UpdateFriendData, nullptr, 0);
    timer->AddDelay<ZFMultiplayer>(20000, this, &ZFMultiplayer::UpdateNetMessages, nullptr, 0);
    timer->AddDelay<ZFMultiplayer>(20000, this, &ZFMultiplayer::SendCharacterState, nullptr, 0);
    timer->AddDelay<ZFMultiplayer>(60000, this, &ZFMultiplayer::FetchTeamRankings, nullptr, 0);
    timer->AddDelay<ZFMultiplayer>(300000000, this, &ZFMultiplayer::FetchTeamAppearances, nullptr, 0);
}

// 002fedb8: friend_reward_table.zcfg: a count (up to 30) then the 0x124 reward records.
void ZFMultiplayer::SerializeInFriendLevels()
{
    void* buffer = BlMutableBuffer_CreateInt(0x2238, __FILE__, __LINE__, nullptr);
    if (BlResourceMgr_LoadBlFile("friend_reward_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr) != 0)
        return;
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    u32* record = data + 1;
    if (data[0] > 30) {
        BlMutableBuffer_Destroy(buffer);
        return;
    }
    for (u32 i = 0; i < data[0]; i++) {
        memcpy(&m_friendRewards[i], record, 0x124);
        record += 0x124 / 4;
    }
    BlMutableBuffer_Destroy(buffer);
}

// 00300a40: registers the help friend's save data and names the walkie talkie friend after it.
void ZFMultiplayer::SetHelpFriendSaveData()
{
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<SHelpFriendSaveData, ZFMultiplayer>(
        kSerialization_GameDataTypeID, kSerialization_MP_HelpQuest, 1, &m_helpFriend, this,
        &ZFMultiplayer::OnConflictingHelpQuestSaveData);
    blSingleton<blStringManager>::Instance()->RemoveString(BlHash("friendname"));
    blSingleton<blStringManager>::Instance()->AddString(BlHash("friendname"), m_helpFriend.name, 0);
}

// 002ff528
u32 ZFMultiplayer::EncodeMessageType(u32 type, u32 subType)
{
    u32 typeMask = 0xf00;
    u32 subTypeMask = 0xff;
    return ((type << 8) & typeMask) | (subType & subTypeMask);
}

// 002ff558
blErrorCode ZFMultiplayer::DecodeMessageType(u32 message, u32* type, u32* subType)
{
    u32 decodedType = (message & 0xf00) >> 8;
    u32 decodedSubType = message & 0xff;
    if (decodedType > 5)
        return kBlErrorBadData;
    *type = decodedType;
    *subType = decodedSubType;
    return kBlErrorSuccess;
}

// 00300f0c
void ZFMultiplayer::AddArgumentKeyValuePair(SMPArgumentStruct& arguments, const char* key, const char* value)
{
    if (arguments.count < 4) {
        arguments.keys[arguments.count] = key;
        arguments.values[arguments.count] = value;
        arguments.count++;
    }
}

// 00300f5c: the friend name the walkie talkie texts fill in.
void ZFMultiplayer::SetWalkieFriendName(const char* name)
{
    u32 hash = BlHash("friendname");
    blSingleton<blStringManager>::Instance()->RemoveString(hash);
    blSingleton<blStringManager>::Instance()->AddString(hash, name, 0);
}

// 002ff114
void ZFMultiplayer::ProcessNetworkMessage(u32 message, void* data, const char* from)
{
    u32 type = 0;
    u32 subType = 0;
    JSONNODE* node = nullptr;
    JSONNODE* text = nullptr;
    if (DecodeMessageType(message, &type, &subType) != kBlErrorSuccess)
        return;
    BlStrCpy(m_lastMessageFromUUID, from, 0x28);
    switch (type) {
    case 0:
        node = json_get(data, kTextMessageType_Names[subType]);
        ProcessTextMessage(node, subType, 0);
        break;
    case 1:
        node = json_get(data, kHelpMessageType_Names[subType]);
        ProcessHelpMessage(node, subType, 0);
        break;
    case 2:
        node = json_get(data, kGiftMessageType_Names[subType]);
        text = json_get(data, "msg");
        ProcessGiftMessage(node, subType, BlHash(from), json_as_string(text));
        break;
    case 3:
        // faithful: the quest message gets no node.
        ProcessQuestMessage(node, subType, 0);
        break;
    case 4:
        ProcessTeamInvniteMessage(data, subType, from);
        break;
    case 5:
        ProcessTeamRequestMessage(data, subType, from);
        break;
    }
}

// 002ff034: true when the status or the body is an error (the message is built but not shown).
int ZFMultiplayer::ProcessCallbackError(blHttpResponseInfo& response)
{
    // the original leaves the message uninitialised when the status is fine.
    char message[128] = {};
    u32 statusError = CheckHTTPResponseError(response.status);
    if (statusError != 0)
        BlStrPrintf(__FILE__, __LINE__, message, 0x80, "\nMultiplayer callback failed with status code: %u\n",
            response.status);
    bool failed;
    if (response.body == nullptr) {
        failed = true;
    } else {
        const char* body = reinterpret_cast<const char*>(response.body);
        u32 bodyError = CheckHTTPBodyError(body);
        if (bodyError != 0) {
            BlStrCat(message, "ZAMF Error code: ", 0x80);
            BlStrCat(message, body, 0x80);
            BlStrCat(message, "\n", 0x80);
        }
        failed = bodyError != 0 || statusError != 0;
    }
    return failed;
}

// 002ff59c: the sender's game center, facebook or player name with the text.
JSONNODE* ZFMultiplayer::CreateTextMessage(const char* text)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_set_name(node, kTextMessageType_Names[0]);
    const char* name = blSingleton<blNetworkManager>::Instance()->GetGameCenterName();
    if (name == nullptr)
        name = blSingleton<blNetworkManager>::Instance()->GetFacebookName();
    if (name == nullptr)
        name = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetName();
    JSONNODE* nameNode = json_new_a("name", name);
    JSONNODE* textNode = json_new_a("message", text);
    json_push_back(node, nameNode);
    json_push_back(node, textNode);
    return node;
}

// 002ff660
JSONNODE* ZFMultiplayer::CreateHelpMessage(u32 type)
{
    const char* name = blSingleton<blNetworkManager>::Instance()->GetGameCenterName();
    if (name == nullptr) {
        name = blSingleton<blNetworkManager>::Instance()->GetFacebookName();
        if (name == nullptr)
            name = "";
    }
    JSONNODE* node = json_new(JSON_NODE);
    json_set_name(node, kHelpMessageType_Names[type]);
    json_push_back(node, json_new_a("name", name));
    return node;
}

// 002ff6f8: faithful: the type is not used.
JSONNODE* ZFMultiplayer::CreateSafehouseMessage(u32 type)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_push_back(node, json_new_i("id", 1));
    return node;
}

// 002ff730
JSONNODE* ZFMultiplayer::CreateQuestMessage()
{
    JSONNODE* node = json_new(JSON_NODE);
    json_push_back(node, json_new_i("id", 0));
    return node;
}

// 002ff764
JSONNODE* ZFMultiplayer::CreateGiftMessage(u32 type)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_set_name(node, kGiftMessageType_Names[type]);
    json_push_back(node, json_new_i("amount", 10));
    return node;
}

// 002ff7c0
JSONNODE* ZFMultiplayer::CreateRequestMessage(u32 player, u32 type)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_set_name(node, kRequestMessageType_Names[type]);
    json_push_back(node, json_new_i("player", player));
    return node;
}

// 002ff820
JSONNODE* ZFMultiplayer::CreateInviteMessage(const char* group, u32 type)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_set_name(node, kInviteMessageType_Names[type]);
    json_push_back(node, json_new_a("groupname", group));
    return node;
}

// 002feed8: an http status as a multiplayer error (0 for none).
u32 ZFMultiplayer::CheckHTTPResponseError(u32 status)
{
    switch (status) {
    case 403:
        return 1;
    case 400:
        return 3;
    case 405:
        return 2;
    case 500:
        return 4;
    }
    return 0;
}

// 00302520: asks for the summaries of friends not updated for over 1000 s; waits 2 s outside gameplay.
void ZFMultiplayer::UpdateFriendData(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay<ZFMultiplayer>(this, &ZFMultiplayer::UpdateFriendData, nullptr);
    GetApp();
    if (!ZombieGame::InGameplayState()) {
        blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(2000, this, &ZFMultiplayer::UpdateFriendData,
            nullptr, 0);
        return;
    }
    blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(20000, this, &ZFMultiplayer::UpdateFriendData,
        nullptr, 0);
    blMutableArray<const char*> uuids;
    u32 count = 0;
    SeedFriendData();
    u32 now = BlGetTimeInMs(0);
    for (u32 i = 0; i < m_pFriends->GetNumItems(); i++) {
        SMPPlayerData* data = &(*m_pFriends)[i];
        u32 age = now - data->updateTime;
        bool stale = age > 999999;
        bool fetch;
        if (BlStrLen(data->name) == 0 || BlStrCmp(data->name, "") == 0 || !stale)
            fetch = false;
        else
            fetch = true;
        if (fetch) {
            const char* name = data->name;
            uuids.PushBack(name);
            count++;
        }
    }
    if (count != 0)
        BetterGetCharacterSummariesWithArray(uuids, L_CharacterSummariesCB);
}

// 00302464: checks the account's and the device's messages every 20 s.
void ZFMultiplayer::UpdateNetMessages(blEvent* event)
{
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->CheckForMessages(L_NetMessageCheckCallback, L_NetMessageTriageCallback,
        blSingleton<blNetworkManager>::Instance()->GetAccountID());
    blSingleton<blNetworkManager>::Instance()->CheckForMessages(L_NetMessageCheckCallback,
        L_NetMessageTriageCallback, BlGetDeviceID());
    blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(20000, this, &ZFMultiplayer::UpdateNetMessages,
        nullptr, 0);
}

// 003026dc: every minute, the active event's team data when the player is on a team.
void ZFMultiplayer::FetchTeamRankings(blEvent* event)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    GetApp();
    if (!ZombieGame::InGameplayState()) {
        blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(60000, this, &ZFMultiplayer::FetchTeamRankings,
            nullptr, 0);
        return;
    }
    bool fetch = false;
    ZFEventManager::SEvent* active = events->GetActiveEventData();
    if (active != nullptr && blSingleton<EpisodeManager>::Instance()->GetPlayer()->IsOnATeam() != 0)
        fetch = true;
    if (fetch)
        GetEventGroupData(active);
    blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(60000, this, &ZFMultiplayer::FetchTeamRankings,
        nullptr, 0);
}

// 003027c0: only reschedules itself (every 300000 s) while in gameplay.
void ZFMultiplayer::FetchTeamAppearances(blEvent* event)
{
    blSingleton<ZFEventManager>::Instance();
    GetApp();
    if (ZombieGame::InGameplayState())
        blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(300000000, this,
            &ZFMultiplayer::FetchTeamAppearances, nullptr, 0);
}

// 002fea7c: refills the friends from the network manager's friend list (up to 50).
void ZFMultiplayer::SeedFriendData()
{
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    u32 count = network->GetNumFriends();
    m_pFriends->RemoveAllItems();
    for (u32 i = 0; i < 50 && i < count; i++) {
        SMPPlayerData data;
        BlMemZero(&data, 0x194);
        const char* id = network->GetFriendAccountID(i);
        network->GetFriendName(i);
        BlStrCpy(data.name, id, 0x20);
        m_pFriends->PushBack(data);
    }
}

// 002fef28
u32 ZFMultiplayer::CheckHTTPBodyError(const char* body)
{
    if (BlStrCmp("2", body) == 0)
        return 1;
    if (BlStrCmp("3", body) == 0)
        return 2;
    if (BlStrCmp("4", body) == 0)
        return 3;
    if (BlStrCmp("No Body Data\nNo valid JSON in request body.", body) == 0)
        return 4;
    if (BlStrCmp("6", body) == 0)
        return 5;
    if (BlStrCmp("8", body) == 0)
        return 6;
    if (BlStrCmp("9", body) == 0)
        return 7;
    return 0;
}

// 00302050
void ZFMultiplayer::KickPlayer(const char* group, const char* token, const char* player)
{
    char command[256];
    if (group != nullptr && token != nullptr) {
        blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
        FormatAPICommand(command, 0x100, 9, group, player, token, nullptr);
        network->SendWebRequest(command, kBlWebRequestDelete, L_GroupCommandCB, nullptr, nullptr, nullptr);
    }
}

// 00302be4: the friend's greeting, or the fallback when they have none.
const char* ZFMultiplayer::GetFriendGreetingMessage(u32 uuidHash, const char* fallback)
{
    const SMPPlayerData* data = GetFriendDataByUUIDHash(uuidHash);
    if (BlStrLen(data->greeting) == 0)
        BlStrCpy(m_greeting, fallback, 0x80);
    else
        BlStrCpy(m_greeting, data->greeting, 0x80);
    return m_greeting;
}

// 00300b70: "command/arg1/..." with as many args as are set; invites (8 and 9) add the token (and inviter).
void ZFMultiplayer::FormatAPICommand(char* buffer, u32 size, u32 command, const char* arg1, const char* arg2,
    const char* arg3, const char* arg4)
{
    u32 count = 0;
    BlMemZero(buffer, size);
    // the slash searches' results are not used.
    if (arg1 != nullptr) {
        BlStrGetFirstCharOccurrence(const_cast<char*>(arg1), '/');
        count++;
    }
    if (arg2 != nullptr) {
        BlStrGetFirstCharOccurrence(const_cast<char*>(arg2), '/');
        count++;
    }
    if (arg3 != nullptr) {
        BlStrGetFirstCharOccurrence(const_cast<char*>(arg3), '/');
        count++;
    }
    if (arg4 != nullptr) {
        BlStrGetFirstCharOccurrence(const_cast<char*>(arg4), '/');
        count++;
    }
    if (command == 8) {
        BlStrPrintf(__FILE__, __LINE__, buffer, size, kAPIInviteFormat_Param22, kAPICommands[command], arg1, arg2,
            arg3, arg4);
    } else if (command == 9) {
        BlStrPrintf(__FILE__, __LINE__, buffer, size, kAPIInviteFormat_Param21, kAPICommands[command], arg1, arg2,
            arg3);
    } else {
        switch (count) {
        case 0:
            BlStrPrintf(__FILE__, __LINE__, buffer, size, kAPIRequestFormat_Param0, kAPICommands[command]);
            break;
        case 1:
            BlStrPrintf(__FILE__, __LINE__, buffer, size, kAPIRequestFormat_Param1, kAPICommands[command], arg1);
            break;
        case 2:
            BlStrPrintf(__FILE__, __LINE__, buffer, size, kAPIRequestFormat_Param2, kAPICommands[command], arg1,
                arg2);
            break;
        case 3:
            BlStrPrintf(__FILE__, __LINE__, buffer, size, kAPIRequestFormat_Param3, kAPICommands[command], arg1,
                arg2, arg3);
            break;
        case 4:
            BlStrPrintf(__FILE__, __LINE__, buffer, size, kAPIRequestFormat_Param4, kAPICommands[command], arg1,
                arg2, arg3, arg4);
            break;
        }
    }
}

// 00300dc4: "?key=value&key=value", spaces as underscores.
void ZFMultiplayer::FormatAPICommandArguments(char* buffer, u32 size, const SMPArgumentStruct& arguments)
{
    char key[128];
    char value[128];
    char pair[128];
    for (u32 i = 0; i < arguments.count; i++) {
        if (i == 0)
            BlStrCat(buffer, "?", size);
        else
            BlStrCat(buffer, "&", size);
        const char* k = arguments.keys[i];
        const char* v = arguments.values[i];
        BlStrCpy(key, k, 0x80);
        BlStrCpy(value, v, 0x80);
        BlStrReplaceChar(key, ' ', '_');
        BlStrReplaceChar(value, ' ', '_');
        if (k != nullptr && v != nullptr) {
            BlMemZero(pair, 0x80);
            BlStrPrintf(__FILE__, __LINE__, pair, 0x80, "%s=%s", key, value);
            BlStrCat(buffer, pair, size);
        }
    }
}

// 002ffab8: debug popups only.
void ZFMultiplayer::ProcessQuestMessage(void* data, u32 type, u32 unused)
{
    switch (type) {
    case 1:
        blSingleton<blPopup>::Instance()->ShowOKPopup("Multiplayer Message",
            "Received message kSharedQuestMessageType_UpdateProgress");
        break;
    case 0:
        blSingleton<blPopup>::Instance()->ShowOKPopup("Multiplayer Message",
            "Received message kSharedQuestMessageType_StartQuest");
        break;
    case 2:
        blSingleton<blPopup>::Instance()->ShowOKPopup("Multiplayer Message",
            "Received message kSharedQuestMessageType_CompletionStatus");
        break;
    }
}

// 003000a8: hands a team invite to the todo hud.
void ZFMultiplayer::ProcessTeamInvniteMessage(void* data, u32 size, const char* sender)
{
    JSONNODE* group = json_get(static_cast<JSONNODE*>(data), "group_data");
    if (group != nullptr) {
        JSONNODE* name = json_get(group, "name");
        if (name != nullptr) {
            const char* groupName = json_as_string(name);
            TodoHud* hud = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
            if (hud != nullptr)
                hud->ProcessGroupInvite(groupName, sender);
        }
    }
    blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Invited", "D_ you were invited to group");
}

// 00302b14: once the team data is in (event 7000), every ranked player becomes a team ally.
void ZFMultiplayer::GroupDataReady(blEvent* event)
{
    RemoveEventCallback<ZFMultiplayer>(7000, this, &ZFMultiplayer::GroupDataReady);
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blMutableArray<ZFEventManager::SEventRanking>* rankings = events->GetRecentRankingQueryList();
    for (u32 i = 0; i < rankings->GetNumItems(); i++) {
        ZFEventManager::SEventRanking ranking;
        memcpy(&ranking, &(*rankings)[i], 0x54);
        events->UpdateTeamAlly(BlHash(ranking.playerID), ranking);
    }
}

// 00301eac
void ZFMultiplayer::JoinGroup(const char* group)
{
    char command[256];
    const char* uuid = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
    if (uuid == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Error", "D_ No player UUID.");
    } else if (group != nullptr) {
        blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
        FormatAPICommand(command, 0x100, 10, group, uuid, nullptr, nullptr);
        network->SendWebRequest(command, kBlWebRequestPut, L_JoinGroupCB, nullptr, "McqUUAtXC7a67u2Bq2npOSmT",
            nullptr);
    }
}

// 00301f7c
void ZFMultiplayer::LeaveGroup(const char* group, const char* token)
{
    char command[256];
    const char* uuid = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
    if (uuid == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Error", "D_ No player UUID.");
    } else if (group != nullptr && token != nullptr) {
        blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
        FormatAPICommand(command, 0x100, 9, group, uuid, token, nullptr);
        network->SendWebRequest(command, kBlWebRequestDelete, L_LeaveGroupCB, nullptr, nullptr, nullptr);
    }
}

// 00302834: asks for the event ranks of the team's players; GroupDataReady handles the reply.
void ZFMultiplayer::GetEventGroupData(const ZFEventManager::SEvent* event)
{
    char eventID[32];
    if (event != nullptr) {
        blMutableArray<const char*> uuids;
        blTeamManager* teams = blSingleton<blTeamManager>::Instance();
        u32 count = teams->GetNumCachedTeamPlayers();
        if (count != 0) {
            blGuardedArray<SMPPlayerData, 10>* players = teams->GetCachedTeamPlayers();
            for (u32 i = 0; i < count; i++) {
                const char* uuid = (*players)[i].uuid;
                uuids.PushBack(uuid);
            }
            if (uuids.GetNumItems() != 0) {
                BlStrPrintf(__FILE__, __LINE__, eventID, 0x20, "%u", event->id);
                m_groupDataReady = &ZFMultiplayer::GroupDataReady;
                AddEventCallback<ZFMultiplayer>(7000, this, m_groupDataReady, nullptr);
                GetUUIDRankingsForEvent(eventID, uuids);
                uuids.RemoveAllItems();
            }
        }
    }
}

// 00303184: keeps the account in a free pending slot (the request's context); with none free the context is
// whatever the stack held in the original.
void ZFMultiplayer::GetSummariesFromAccount(const char* account)
{
    char command[256];
    char* context = nullptr;
    for (u32 i = 0; i < 50; i++) {
        if (m_pendingSummaries[i][0] == '\0') {
            BlStrCpy(m_pendingSummaries[i], account, 0x28);
            context = m_pendingSummaries[i];
            break;
        }
    }
    FormatAPICommand(command, 0x100, 0, account, nullptr, nullptr, nullptr);
    blSingleton<blNetworkManager>::Instance()->SendWebRequest(command, kBlWebRequestGet, L_SummariesFromAccountCB,
        nullptr, "Q)2o=N#~+b&&jm(D!vC_zb#zK", context);
}

// 002ff880: a friend's text message shows on the walkie talkie.
void ZFMultiplayer::ProcessTextMessage(void* data, u32 size, u32 unused)
{
    if (data != nullptr) {
        JSONNODE* nameNode = json_get(static_cast<JSONNODE*>(data), "name");
        JSONNODE* textNode = json_get(static_cast<JSONNODE*>(data), "message");
        const char* name = json_as_string(nameNode);
        const char* text = json_as_string(textNode);
        SetWalkieFriendName(name);
        u32 hash = BlHash("chattext");
        blSingleton<blStringManager>::Instance()->RemoveString(hash);
        blSingleton<blStringManager>::Instance()->AddString(hash, text, 0);
        blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("showTextMessage"), 1, 0);
        blSingleton<EpisodeManager>::Instance()->OnNextFrameRefreshNPCs();
    }
}

// 0030095c
blErrorCode ZFMultiplayer::ParseGroupMemberJSON(void* json, SGroupMember& member)
{
    if (json == nullptr)
        return kBlErrorBadData;
    JSONNODE* node = static_cast<JSONNODE*>(json);
    JSONNODE* joinTime = json_get(node, "join_time");
    JSONNODE* token = json_get(node, "token");
    JSONNODE* score = json_get(node, "score");
    BlStrCpy(member.name, json_name(node), 0x28);
    if (joinTime != nullptr)
        member.unknown48 = json_as_int(joinTime);
    if (token != nullptr)
        BlStrCpy(member.token, json_as_string(token), 0x20);
    if (score != nullptr)
        member.score = json_as_int(score);
    return kBlErrorSuccess;
}

// 003032e4: posts {"ids": [...]} to summaries.
void ZFMultiplayer::BetterGetCharacterSummariesWithArray(blMutableArray<const char*>& uuids,
    void (*callback)(blHttpResponseInfo&, blWebRequestUserData*))
{
    char command[256];
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->OpenJNode("root");
    void* array = network->CreateJArray("ids");
    for (u32 i = 0; i < uuids.GetNumItems(); i++) {
        if (uuids[i] != nullptr)
            network->PushJArrayEntry(array, uuids[i]);
    }
    network->PushJArray(array);
    network->CloseJArray();
    network->CloseJNode();
    FormatAPICommand(command, 0x100, 1, nullptr, nullptr, nullptr, nullptr);
    network->SendWebRequest(command, kBlWebRequestPost, callback, nullptr, "=kqY`R~CYkW~pKENClr){!]x}Ps", nullptr);
}

// 00303414: the older version; builds the id array by hand and does not close it.
void ZFMultiplayer::GetCharacterSummariesWithArray(blGuardedArray<const char*, 5> uuids, u32 count,
    void (*callback)(blHttpResponseInfo&, blWebRequestUserData*))
{
    char command[256];
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->OpenJNode("root");
    JSONNODE* array = json_new(JSON_ARRAY);
    json_set_name(array, "ids");
    for (u32 i = 0; i < count; i++) {
        if (uuids[i] != nullptr)
            json_push_back(array, json_new_a("id", uuids[i]));
    }
    network->PushJArray(array);
    network->CloseJNode();
    FormatAPICommand(command, 0x100, 1, nullptr, nullptr, nullptr, nullptr);
    network->SendWebRequest(command, kBlWebRequestPost, callback, nullptr, "=kqY`R~CYkW~pKENClr){!]x}Ps", nullptr);
}

// the zf_charactercallbacks.h callbacks (instances in this object).
// 002fdf8c: fills the friends' accounts and characters; retries the friend data in 2 s on a failure.
void L_CharacterSummariesCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        blSingleton<blTimer>::Instance()->RemoveDelay<ZFMultiplayer>(blSingleton<ZFMultiplayer>::Instance(),
            &ZFMultiplayer::UpdateFriendData, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(2000, blSingleton<ZFMultiplayer>::Instance(),
            &ZFMultiplayer::UpdateFriendData, nullptr, 0);
        return;
    }
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr) {
        blSingleton<blTimer>::Instance()->RemoveDelay<ZFMultiplayer>(blSingleton<ZFMultiplayer>::Instance(),
            &ZFMultiplayer::UpdateFriendData, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(2000, blSingleton<ZFMultiplayer>::Instance(),
            &ZFMultiplayer::UpdateFriendData, nullptr, 0);
        return;
    }
    JSONNODE* summaries = json_get(json, "summaries");
    if (json_empty(summaries) != 0) {
        blSingleton<blTimer>::Instance()->RemoveDelay<ZFMultiplayer>(blSingleton<ZFMultiplayer>::Instance(),
            &ZFMultiplayer::UpdateFriendData, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay<ZFMultiplayer>(2000, blSingleton<ZFMultiplayer>::Instance(),
            &ZFMultiplayer::UpdateFriendData, nullptr, 0);
        json_delete(json);
        return;
    }
    bool updated = false;
    int i = 0;
    JSONNODE* summary;
    while ((summary = json_at(summaries, i)) != nullptr) {
        bool found = false;
        i++;
        JSONNODE* chars = json_get(summary, "chars");
        if (json_empty(chars) != 0)
            continue;
        const char* name = json_name(summary);
        if (name == nullptr)
            continue;
        ZFMultiplayer::SMPPlayerData* data = mp->GetFriendDataByGCIDHashNonConst(BlHash(name));
        if (data == nullptr)
            continue;
        JSONNODE* info = json_get(summary, "info");
        JSONNODE* account;
        if (json_empty(info) == 0 && (account = json_get(info, "acct")) != nullptr) {
            L_BlStrCpy(data->uuid, json_as_string(account), 0x28, "zf_charactercallbacks.h", 0x60);
            found = true;
        }
        if (!found)
            continue;
        JSONNODE* character = json_get(chars, "0");
        JSONNODE* first = json_at(chars, 0);
        if (character == nullptr)
            character = first;
        if (character != nullptr) {
            mp->ProcessCharacterJSONNode(character, data);
            mp->FriendCharacterUpdated(data);
            updated = true;
        }
        if (name != nullptr) {
            const char* friendName = blSingleton<blNetworkManager>::Instance()->GetFriendName(name);
            if (friendName != nullptr)
                L_BlStrCpy(data->displayName, friendName, 0x20, "zf_charactercallbacks.h", 0x82);
        }
        if (BlStrLen(data->displayName) == 0)
            L_BlStrCpy(data->displayName, "Unknown Survivor", 0x20, "zf_charactercallbacks.h", 0x89);
    }
    ZFDataReadyEvent ready(0x1b5a, nullptr);
    mp->RaiseEvent(&ready);
    if (updated) {
        ZFDataReadyEvent event(0x1b59, nullptr);
        mp->RaiseEvent(&event);
    }
    json_delete(json);
}

// 002fdbac
void L_EventRankForPlayerCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFEventManager::SEventRanking player; // filled and never used
    ZFEventManager::SEventRanking ranking;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    u32 id = 0;
    JSONNODE* node = json_get(json, "player_rank");
    if (node != nullptr)
        player.rank = json_as_int(node);
    node = json_get(json, "category");
    if (node != nullptr) {
        id = (u32)atoll(json_as_string(node));
        player.eventID = id;
    }
    JSONNODE* neighbours = json_get(json, "neighbours");
    if (json_empty(neighbours) != 0) {
        json_delete(json);
        return;
    }
    // faithful: the index only moves on a parsed entry, so a bad one loops forever.
    for (int i = 0; (node = json_at(neighbours, i)) != nullptr;) {
        if (ZFEventManager::ParseRankingJSON(node, id, &ranking) == kBlErrorSuccess) {
            events->UpdatePlayerEventRanking(ranking);
            i++;
        }
    }
    events->SortCurrentEventRankings();
    json_delete(json);
    ZFDataReadyEvent event(7000, nullptr);
    events->RaiseEvent(&event);
    EventHud* hud = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
    if (hud != nullptr)
        hud->UpdateToLatestEventProgress(0, 1);
}

// 002fd080
void L_GroupRankForEventCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFEventManager::SGroupRanking ranking;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    JSONNODE* rank = json_get(json, "group_rank");
    JSONNODE* category = json_get(json, "category");
    JSONNODE* total = json_get(json, "tot");
    JSONNODE* neighbours = json_get(json, "neighbours");
    if (rank == nullptr || total == nullptr || category == nullptr || neighbours == nullptr) {
        json_delete(json);
        return;
    }
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    u32 id = (u32)atoll(json_as_string(category));
    JSONNODE* node;
    for (int i = 0; (node = json_at(neighbours, i)) != nullptr; i++) {
        if (ZFEventManager::ParseGroupRankingJSON(node, id, &ranking) == kBlErrorSuccess) {
            events->CacheGroupRank(ranking);
            ZFDataReadyEvent event(0x1b5b, &ranking);
            mp->RaiseEvent(&event);
        }
    }
    json_delete(json);
}

// 002fd204
void L_GroupRankingsCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFEventManager::SGroupRanking ranking;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    JSONNODE* ranks = json_get(json, "ranks");
    if (ranks == nullptr) {
        json_delete(json);
        return;
    }
    JSONNODE* category = json_get(json, "category");
    if (category == nullptr) {
        json_delete(json);
        return;
    }
    u32 id = (u32)atoll(json_as_string(category));
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    events->ClearRecentGroupQueryList();
    JSONNODE* node;
    for (int i = 0; (node = json_at(ranks, i)) != nullptr; i++) {
        if (ZFEventManager::ParseGroupRankingJSON(node, id, &ranking) == kBlErrorSuccess)
            events->AddGroupRankingToRecentQueryList(ranking);
    }
    ZFDataReadyEvent event(0x1b5b, nullptr);
    mp->RaiseEvent(&event);
    json_delete(json);
}

// 002fdd70
void L_RankingsRangeCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFEventManager::SEventRanking ranking;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    JSONNODE* ranks = json_get(json, "ranks");
    if (ranks == nullptr) {
        json_delete(json);
        return;
    }
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    events->ClearRecentQueryList();
    JSONNODE* node;
    for (int i = 0; (node = json_at(ranks, i)) != nullptr; i++) {
        if (ZFEventManager::ParseRankingJSON(node, 0, &ranking) == kBlErrorSuccess) {
            events->AddRankingToRecentQueryList(ranking);
            mp->GetCharacterSummary("", ranking.playerID);
        }
    }
    ZFDataReadyEvent event(7000, nullptr);
    mp->RaiseEvent(&event);
    json_delete(json);
}

// 002fd668
void L_JoinGroupCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::SGroup group;
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        ZFGroupEvent event(0x1bc0, nullptr);
        mp->RaiseEvent(&event);
        return;
    }
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr) {
        ZFGroupEvent event(0x1bc0, nullptr);
        mp->RaiseEvent(&event);
        return;
    }
    JSONNODE* node = json_at(json, 0);
    if (node == nullptr) {
        ZFGroupEvent event(0x1bc0, nullptr);
        mp->RaiseEvent(&event);
        json_delete(json);
        BlDebug_PushError(kBlErrorBadData, "zf_groupcallbacks.h", 0x157, false);
        return;
    }
    blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ParseGroupJSON(node, group) == kBlErrorSuccess) {
        ZFGroupEvent event(0x1bbf, &group);
        mp->RaiseEvent(&event);
    } else {
        ZFGroupEvent event(0x1bc0, nullptr);
        mp->RaiseEvent(&event);
    }
    json_delete(json);
}

// 002fcef0
void L_LeaveGroupCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        ZFGroupEvent event(0x1bc8, userData->values[8]);
        mp->RaiseEvent(&event);
        return;
    }
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    if (json_empty(json_get(json, "summaries")) == 0) {
        ZFGroupEvent event(0x1bc9, userData->values[8]);
        mp->RaiseEvent(&event);
        json_delete(json);
    } else {
        json_delete(json);
    }
}

// 002fe388
void L_SummariesFromAccountCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::SMPPlayerData player;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    JSONNODE* summaries = json_get(json, "summaries");
    if (json_empty(summaries) != 0) {
        json_delete(json);
        return;
    }
    bool updated = false;
    int i = 0;
    JSONNODE* summary;
    while ((summary = json_at(summaries, i)) != nullptr) {
        i++;
        const char* name = json_as_string(json_get(summary, "name"));
        if (name == nullptr)
            continue;
        ZFMultiplayer::SMPPlayerData* data = mp->GetFriendDataByGCIDHashNonConst(BlHash(name));
        if (data != nullptr) {
            ZFDataReadyEvent event(0x1b5a, data);
            mp->RaiseEvent(&event);
            if (name != nullptr) {
                const char* friendName = blSingleton<blNetworkManager>::Instance()->GetFriendName(name);
                if (friendName == nullptr)
                    L_BlStrCpy(data->displayName, "Unknown", 0x20, "zf_charactercallbacks.h", 0xdb);
                else
                    L_BlStrCpy(data->displayName, friendName, 0x20, "zf_charactercallbacks.h", 0xd6);
            }
        }
        if (data == nullptr) {
            BlMemZero(&player, sizeof(player));
            mp->ProcessCharacterJSONNode(summary, &player);
            if (userData != nullptr && userData->values[8] != nullptr) {
                L_BlStrCpy(player.uuid, static_cast<const char*>(userData->values[8]), 0x28,
                    "zf_charactercallbacks.h", 0xec);
                // faithful: clears the first byte of the user data, not the uuid it points to.
                *reinterpret_cast<u8*>(userData) = 0;
            }
            mp->CachePlayer(player);
            ZFDataReadyEvent event(0x1b5a, &player);
            mp->RaiseEvent(&event);
        } else {
            mp->ProcessCharacterJSONNode(summary, data);
            mp->FriendCharacterUpdated(data);
            updated = true;
        }
    }
    if (updated) {
        ZFDataReadyEvent event(0x1b59, nullptr);
        mp->RaiseEvent(&event);
    }
    json_delete(json);
}

// 002fd904
void L_GroupInfoSingleCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::SGroup group;
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Can't Get Group Info",
            "D_ There was a problem retrieving group information.");
        return;
    }
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr) {
        ZFGroupEvent event(0x1bc3, nullptr);
        mp->RaiseEvent(&event);
        return;
    }
    JSONNODE* node = json_at(json, 0);
    if (node == nullptr) {
        json_delete(json);
        BlDebug_PushError(kBlErrorBadData, "zf_groupcallbacks.h", 0x1a9, false);
        return;
    }
    if (ZFMultiplayer::ParseGroupJSON(node, group) == kBlErrorSuccess) {
        ZFGroupEvent event(0x1bc2, &group);
        mp->RaiseEvent(&event);
        blSingleton<ZFMultiplayer>::Instance()->CacheSearchedGroup(group);
    } else {
        ZFGroupEvent event(0x1bc3, json_name(node));
        mp->RaiseEvent(&event);
    }
    json_delete(json);
}

// 002fd360
void L_InvitePlayerCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ProcessCallbackError(response) == 0) {
        ZFGroupEvent event(0x1bc5, nullptr);
        mp->RaiseEvent(&event);
    } else {
        ZFGroupEvent event(0x1bc4, nullptr);
        mp->RaiseEvent(&event);
    }
}

// 002fdea0
void L_UUIDRankingsCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFEventManager::SEventRanking ranking;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    events->ClearRecentQueryList();
    JSONNODE* node;
    for (int i = 0; (node = json_at(json, i)) != nullptr; i++) {
        if (ZFEventManager::ParseSimpleRankingJSON(node, &ranking) == kBlErrorSuccess)
            events->AddRankingToRecentQueryList(ranking);
    }
    json_delete(json);
    ZFDataReadyEvent event(7000, nullptr);
    mp->RaiseEvent(&event);
}

// 002fd7cc
void L_GroupInfoMultipleCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::SGroup group;
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Can't Get Group Info",
            "D_ There was a problem retrieving group information.");
        return;
    }
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr) {
        ZFGroupEvent event(0x1bc3, nullptr);
        mp->RaiseEvent(&event);
        return;
    }
    // faithful: the reply is never deleted.
    json_at(json, 0);
    JSONNODE* node;
    for (int i = 0; (node = json_at(json, i)) != nullptr; i++) {
        if (ZFMultiplayer::ParseGroupJSON(node, group) == kBlErrorSuccess) {
            ZFGroupEvent event(0x1bc2, &group);
            mp->RaiseEvent(&event);
            blSingleton<ZFMultiplayer>::Instance()->CacheRankedGroup(group);
        }
    }
}

// 002fda6c
void L_RandomGroupSetCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::SGroup group;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Can't Get Group Info",
            "D_ There was a problem retrieving random group information.");
        return;
    }
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    blMutableArray<ZFMultiplayer::SGroup> groups;
    JSONNODE* node;
    for (int i = 0; (node = json_at(json, i)) != nullptr; i++) {
        if (ZFMultiplayer::ParseGroupJSON(node, group) == kBlErrorSuccess) {
            groups.PushBack(group);
            blSingleton<ZFMultiplayer>::Instance()->CacheRandomGroup(group);
        }
    }
    ZFGroupEvent event(0x1bbe, &groups);
    mp->RaiseEvent(&event);
    json_delete(json);
}

// 002fcfb8
void L_GroupCommandCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        ZFGroupEvent event(0x1bc6, userData->values[8]);
        mp->RaiseEvent(&event);
        return;
    }
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    if (json_empty(json_get(json, "summaries")) == 0) {
        ZFGroupEvent event(0x1bc7, userData->values[8]);
        mp->RaiseEvent(&event);
        json_delete(json);
    } else {
        json_delete(json);
    }
}

// 002fd3c8 (no symbol, name invented: the CreateGroup reply): 0x1bbc with the new group, 0x1bbd on a failure.
void L_CreateGroupCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::SGroup group;
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    if (ZFMultiplayer::ProcessCallbackError(response) != 0) {
        ZFGroupEvent event(0x1bbd, nullptr);
        mp->RaiseEvent(&event);
        return;
    }
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr) {
        ZFGroupEvent event(0x1bbd, nullptr);
        mp->RaiseEvent(&event);
        return;
    }
    JSONNODE* node = json_at(json, 0);
    if (node == nullptr) {
        ZFGroupEvent event(0x1bbd, nullptr);
        mp->RaiseEvent(&event);
        json_delete(json);
        BlDebug_PushError(kBlErrorBadData, "zf_groupcallbacks.h", 0xec, false);
        return;
    }
    if (ZFMultiplayer::ParseGroupJSON(node, group) == kBlErrorSuccess) {
        ZFGroupEvent event(0x1bbc, &group);
        mp->RaiseEvent(&event);
    } else {
        ZFGroupEvent event(0x1bbd, &group);
        mp->RaiseEvent(&event);
    }
    json_delete(json);
}

// 002fd520 (no symbol, name invented; no user in this object): 0x1bc1 with every group in the reply.
void L_GroupListCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFMultiplayer::SGroup group;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    if (json_at(json, 0) == nullptr) {
        json_delete(json);
        BlDebug_PushError(kBlErrorBadData, "zf_groupcallbacks.h", 0x116, false);
        return;
    }
    ZFMultiplayer* mp = blSingleton<ZFMultiplayer>::Instance();
    blMutableArray<ZFMultiplayer::SGroup> groups;
    JSONNODE* node;
    for (int i = 0; (node = json_at(json, i)) != nullptr; i++) {
        if (ZFMultiplayer::ParseGroupJSON(node, group) == kBlErrorSuccess)
            groups.PushBack(group);
    }
    ZFGroupEvent event(0x1bc1, &groups);
    mp->RaiseEvent(&event);
    json_delete(json);
}

// 00300604
blErrorCode ZFMultiplayer::ParseGroupJSON(JSONNODE* json, SGroup& group)
{
    SGroupMember member;
    if (json == nullptr)
        return kBlErrorBadData;
    BlMemZero(&group, sizeof(group));
    JSONNODE* members = json_get(json, "members");
    JSONNODE* membership = json_get(json, "membership");
    JSONNODE* leader = json_get(json, "leader");
    JSONNODE* token = json_get(json, "token");
    JSONNODE* score = json_get(json, "total_score");
    JSONNODE* metadata = json_get(json, "metadata");
    if (membership == nullptr || members == nullptr || leader == nullptr)
        return kBlErrorBadData;
    BlStrCpy(group.name, json_name(json), 0x20);
    if (token != nullptr)
        BlStrCpy(group.token, json_as_string(token), 0x20);
    if (score != nullptr)
        group.score = json_as_int(score);
    u32 type = BlHash(json_as_string(membership));
    if (BlHash("open") == type)
        group.unknown68 = 0;
    else if (BlHash("invite") == type)
        group.unknown68 = 1;
    else if (BlHash("closed") == type)
        group.unknown68 = 2;
    group.backColour = 0xff000000;
    group.frontColour = 0xffffffff;
    group.iconFront = 0;
    group.iconBack = 0;
    JSONNODE* icon;
    if (metadata != nullptr && (icon = json_get(metadata, "icon")) != nullptr) {
        JSONNODE* frontIcon = json_get(icon, "front_icon");
        JSONNODE* frontColour = json_get(icon, "front_colour");
        JSONNODE* backColour = json_get(icon, "back_colour");
        JSONNODE* backIcon = json_get(icon, "back_icon");
        group.backColour = json_as_int(backColour);
        group.frontColour = json_as_int(frontColour);
        group.iconFront = json_as_int(frontIcon);
        group.iconBack = json_as_int(backIcon);
    }
    BlStrCpy(group.owner, json_as_string(leader), 0x28);
    // faithful: no bound on the member count; a bad member is retried forever.
    u32 count = 0;
    JSONNODE* node;
    while ((node = json_at(members, count)) != nullptr) {
        BlMemZero(&member, sizeof(member));
        if (ParseGroupMemberJSON(node, member) == kBlErrorSuccess) {
            BlMemCpy(&group.members[count], &member, sizeof(member));
            count++;
        }
    }
    return kBlErrorSuccess;
}

// 00303564: posts the player's summary (stats, look, push token, ids) to the account.
void ZFMultiplayer::SendCharacterSummary()
{
    char value[0x20];
    char number[0x20];
    char command[256];
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    DPlayer* player = episodes->GetPlayer();
    if (player == nullptr)
        return;
    GetApp();
    if (!ZombieGame::InGameplayState())
        return;
    SPlayerSaveData* save = player->GetSaveData();
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    const u8* token = BlPushNotifications_GetTokenData();
    CharacterBase::SCustomization* look = player->As<CharacterBase>(nullptr)->GetCustomiztions();
    network->OpenJNode("root");
    network->OpenJNode("summary");
    network->PushJNode("name", player->GetName());
    network->PushJNode("team", DPlayer::GetTeam());
    network->PushJNode("level", player->GetAttributeValue(ICharacter::kAttributeLevel));
    network->PushJNode("items_used", player->GetTotalItemsUsed());
    network->PushJNode("kills", player->GetTotalEnemiesKilled());
    network->PushJNode("weapon", player->GetShownWeaponID());
    network->PushJNode("episodeID", save->episode);
    network->PushJNode("locationID", episodes->GetCurrentLocationHash());
    network->OpenJNode("skills");
    // faithful: health and luck send the attack points.
    BlStrPrintf(__FILE__, __LINE__, value, 0x20, "%u", player->GetAttributeValue(ICharacter::kAttributeStatAttack));
    network->PushJNode("attack", value);
    BlStrPrintf(__FILE__, __LINE__, value, 0x20, "%u", player->GetAttributeValue(ICharacter::kAttributeStatEnergy));
    network->PushJNode("energy", value);
    BlStrPrintf(__FILE__, __LINE__, value, 0x20, "%u", player->GetAttributeValue(ICharacter::kAttributeStatAttack));
    network->PushJNode("health", value);
    BlStrPrintf(__FILE__, __LINE__, value, 0x20, "%u", player->GetAttributeValue(ICharacter::kAttributeStatAttack));
    network->PushJNode("luck", value);
    network->CloseJNode();
    network->OpenJNode("customizations");
    BlStrPrintf(__FILE__, __LINE__, number, 0x20, "%u", look->gender);
    network->PushJNode("gender", number);
    BlStrPrintf(__FILE__, __LINE__, number, 0x20, "%u", look->unknown0);
    network->PushJNode("name", number);
    JSONNODE* array = json_new(JSON_ARRAY);
    json_set_name(array, "base_colours");
    for (u32 i = 0; i < 3; i++)
        json_push_back(array, json_new_i("colour", look->colours[i]));
    network->PushJArray(array);
    array = json_new(JSON_ARRAY);
    json_set_name(array, "customization_names");
    for (u32 i = 0; i < 12; i++)
        json_push_back(array, json_new_i("customization", look->customizations[i]));
    network->PushJArray(array);
    array = json_new(JSON_ARRAY);
    json_set_name(array, "customization_colours");
    for (u32 i = 0; i < 12; i++)
        json_push_back(array, json_new_i("customizationcolour", look->slotColours[i]));
    network->PushJArray(array);
    network->CloseJNode();
    network->CloseJNode();
    network->PushJNode("push_token", token, 0);
    network->PushJArray_MyIdList();
    network->CloseJNode();
    FormatAPICommand(command, 0x100, 0, blSingleton<blNetworkManager>::Instance()->GetAccountID(), "0", nullptr,
        nullptr);
    network->SendWebRequest(command, kBlWebRequestPost, L_CommandCallback, nullptr, "sddH+M~b9EavHA^HzMkIf^E=",
        nullptr);
}

// 00300fcc
int ZFMultiplayer::CacheRankedGroup(SGroup& group)
{
    if (BlHash(group.name) == BlHash(blSingleton<blTeamManager>::Instance()->GetTeamName()))
        return 0;
    for (u32 i = 0; i < m_numRankedGroups; i++) {
        if (BlHash(m_rankedGroups[i].name) == BlHash(group.name)) {
            m_rankedGroups.RemoveAt(i);
            memcpy(&m_rankedGroups[m_numRankedGroups - 1], &group, sizeof(group));
            return 1;
        }
    }
    if (m_numRankedGroups < 50) {
        memcpy(&m_rankedGroups[m_numRankedGroups++], &group, sizeof(group));
    } else {
        m_rankedGroups.RemoveAt(0);
        memcpy(&m_rankedGroups[49], &group, sizeof(group));
    }
    return 1;
}

// 00301128
int ZFMultiplayer::CacheRandomGroup(SGroup& group)
{
    if (BlHash(group.name) == BlHash(blSingleton<blTeamManager>::Instance()->GetTeamName()))
        return 0;
    for (u32 i = 0; i < m_numCachedRandomGroups; i++) {
        if (BlHash(m_cachedRandomGroups[i].name) == BlHash(group.name)) {
            m_cachedRandomGroups.RemoveAt(i);
            memcpy(&m_cachedRandomGroups[m_numCachedRandomGroups - 1], &group, sizeof(group));
            return 1;
        }
    }
    if (m_numCachedRandomGroups < 10) {
        memcpy(&m_cachedRandomGroups[m_numCachedRandomGroups++], &group, sizeof(group));
    } else {
        m_cachedRandomGroups.RemoveAt(0);
        memcpy(&m_cachedRandomGroups[9], &group, sizeof(group));
    }
    return 1;
}

// 00301288
int ZFMultiplayer::CacheSearchedGroup(SGroup& group)
{
    for (u32 i = 0; i < m_numCachedSearchGroups; i++) {
        if (BlHash(m_cachedSearchGroups[i].name) == BlHash(group.name)) {
            m_cachedSearchGroups.RemoveAt(i);
            memcpy(&m_cachedSearchGroups[m_numCachedSearchGroups - 1], &group, sizeof(group));
            return 1;
        }
    }
    if (m_numCachedSearchGroups < 10) {
        memcpy(&m_cachedSearchGroups[m_numCachedSearchGroups++], &group, sizeof(group));
    } else {
        m_cachedSearchGroups.RemoveAt(0);
        memcpy(&m_cachedSearchGroups[9], &group, sizeof(group));
    }
    return 1;
}

// 0030015c: a character summary node into the player data.
void ZFMultiplayer::ProcessCharacterJSONNode(JSONNODE* json, SMPPlayerData* data)
{
    if (json_empty(json) != 0)
        return;
    JSONNODE* node = json_get(json, "name");
    if (node != nullptr) {
        // faithful: the uuid only gets 0x20 bytes.
        if (data->uuid[0] == '\0')
            BlStrCpy(data->uuid, json_as_string(node), 0x20);
        if (data->uuid[0] != '\0')
            data->uuidHash = BlHash(data->uuid);
    }
    node = json_get(json, "greeting");
    if (node != nullptr)
        BlStrCpy(data->greeting, json_as_string(node), 0x80);
    node = json_get(json, "episodeID");
    if (node != nullptr)
        data->episode = json_as_int(node);
    node = json_get(json, "locationID");
    if (node != nullptr)
        data->location = json_as_int(node);
    node = json_get(json, "level");
    if (node != nullptr)
        data->available = json_as_int(node);
    node = json_get(json, "kills");
    if (node != nullptr)
        data->kills = json_as_int(node);
    node = json_get(json, "items_used");
    if (node != nullptr)
        data->itemsUsed = json_as_int(node);
    node = json_get(json, "weapon");
    if (node != nullptr)
        data->weapon = json_as_int(node);
    JSONNODE* skills = json_get(json, "skills");
    if (skills != nullptr) {
        if (json_empty(skills) != 0)
            return;
        node = json_get(skills, "attack");
        if (node != nullptr)
            data->skills[0] = json_as_int(node);
        node = json_get(skills, "energy");
        if (node != nullptr)
            data->skills[1] = json_as_int(node);
        node = json_get(skills, "health");
        if (node != nullptr)
            data->skills[2] = json_as_int(node);
        node = json_get(skills, "luck");
        if (node != nullptr)
            data->skills[3] = json_as_int(node);
    }
    JSONNODE* look = json_get(json, "customizations");
    if (look == nullptr || json_empty(look) != 0)
        return;
    node = json_get(look, "name");
    if (node != nullptr)
        data->customization.unknown0 = json_as_int(node);
    node = json_get(look, "gender");
    if (node != nullptr)
        data->customization.gender = json_as_int(node);
    JSONNODE* array = json_get(look, "base_colours");
    for (u32 i = 0; (node = json_at(array, i)) != nullptr; i++) {
        if (node != nullptr)
            data->customization.colours[i] = json_as_int(node);
    }
    array = json_get(look, "customization_names");
    for (u32 i = 0; (node = json_at(array, i)) != nullptr; i++) {
        if (node != nullptr)
            data->customization.customizations[i] = json_as_int(node);
    }
    array = json_get(look, "customization_colours");
    for (u32 i = 0; (node = json_at(array, i)) != nullptr; i++) {
        if (node != nullptr)
            data->customization.slotColours[i] = json_as_int(node);
    }
}

// 002fe5fc (no symbol, name invented: the SendEventScoresForPlayer reply): the player's ranks and the totals.
void L_EventScoresCB(blHttpResponseInfo& response, blWebRequestUserData* userData)
{
    ZFEventManager::SEventRanking ranking;
    if (ZFMultiplayer::ProcessCallbackError(response) != 0)
        return;
    if (GetApp()->IsReady() == 0)
        return;
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    JSONNODE* json = json_parse((const char*)response.body);
    if (json == nullptr)
        return;
    JSONNODE* ranks = json_get(json, "ranks");
    if (json_empty(ranks) != 0) {
        json_delete(json);
        return;
    }
    int i = 0;
    JSONNODE* node;
    while ((node = json_at(ranks, i)) != nullptr) {
        i++;
        ZFEventManager::ParseScoreJSON(node, &ranking);
        L_BlStrCpy(ranking.playerID, player->GetUUID(), 0x28, "zf_charactercallbacks.h", 0x12d);
        L_BlStrCpy(ranking.name, player->GetName(), 0x20, "zf_charactercallbacks.h", 0x12e);
        events->UpdatePlayerEventRanking(ranking);
    }
    JSONNODE* totals = json_get(json, "totals");
    if (totals == nullptr) {
        json_delete(json);
        return;
    }
    for (int j = 0; (node = json_at(totals, j)) != nullptr; j++) {
        u32 id = (u32)atoll(json_name(node));
        events->SetEventRankTotal(id, json_as_int(node));
    }
    json_delete(json);
    events->SortCurrentEventRankings();
    blSingleton<GameplayState>::Instance()->TriggerEventHUDUpdate();
}

// 003013b0: the team manager keeps its own players.
int ZFMultiplayer::CachePlayer(SMPPlayerData& data)
{
    if (blSingleton<blTeamManager>::Instance()->CachePlayer(data) != 0)
        return 1;
    for (u32 i = 0; i < m_numCachedPlayers; i++) {
        if (BlHash(m_cachedPlayers[i].uuid) == BlHash(data.uuid)) {
            m_cachedPlayers.RemoveAt(i);
            memcpy(&m_cachedPlayers[m_numCachedPlayers - 1], &data, sizeof(data));
            return 1;
        }
    }
    if (m_numCachedPlayers < 50) {
        memcpy(&m_cachedPlayers[m_numCachedPlayers++], &data, sizeof(data));
    } else {
        m_cachedPlayers.RemoveAt(0);
        memcpy(&m_cachedPlayers[49], &data, sizeof(data));
    }
    return 1;
}

// 00301a3c
int ZFMultiplayer::CacheRankedPlayer(SMPPlayerData& data)
{
    for (u32 i = 0; i < m_numRankedPlayers; i++) {
        if (BlHash(m_rankedPlayers[i].uuid) == BlHash(data.uuid)) {
            m_rankedPlayers.RemoveAt(i);
            memcpy(&m_rankedPlayers[m_numRankedPlayers - 1], &data, sizeof(data));
            return 1;
        }
    }
    if (m_numRankedPlayers < 10) {
        memcpy(&m_rankedPlayers[m_numRankedPlayers++], &data, sizeof(data));
    } else {
        m_rankedPlayers.RemoveAt(0);
        memcpy(&m_rankedPlayers[9], &data, sizeof(data));
    }
    return 1;
}

// 00301c3c
void ZFMultiplayer::CreateGroup(const char* group, u32 membership, u32 frontIcon, u32 frontColour, u32 backIcon,
    u32 backColour)
{
    char command[256];
    if (group == nullptr)
        return;
    const char* uuid = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
    if (uuid == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Error", "D_ No player UUID.");
        return;
    }
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->OpenJNode("root");
    network->PushJNode("owner", uuid);
    if (membership == 0) {
        network->PushJNode("membership", "open");
    } else if (membership == 2) {
        network->PushJNode("membership", "closed");
    } else if (membership == 1) {
        network->PushJNode("membership", "invite");
    } else {
        network->CloseJNode();
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Error", "D_ Bad membership type");
        return;
    }
    network->OpenJNode("metadata");
    network->OpenJNode("icon");
    network->PushJNode("front_colour", frontColour);
    network->PushJNode("front_icon", frontIcon);
    network->PushJNode("back_colour", backColour);
    network->PushJNode("back_icon", backIcon);
    network->CloseJNode();
    network->CloseJNode();
    network->CloseJNode();
    FormatAPICommand(command, 0x100, 7, group, nullptr, nullptr, nullptr);
    network->SendWebRequest(command, kBlWebRequestPost, L_CreateGroupCB, nullptr, "bJipeCtuDj5ghIe4QGaD", nullptr);
}

// 002ff954
void ZFMultiplayer::ProcessHelpMessage(JSONNODE* json, u32 type, u32 unused)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (json == nullptr)
        return;
    const char* name = json_as_string(json_get(json, "name"));
    if (type == 0) {
        const char* player = blSingleton<blNetworkManager>::Instance()->GetGameCenterName();
        if (player == nullptr) {
            player = blSingleton<blNetworkManager>::Instance()->GetFacebookName();
            if (player == nullptr)
                player = "";
        }
        u32 hash = BlHash("playername");
        strings->RemoveString(hash);
        strings->AddString(hash, player, 0);
        SetWalkieFriendName(name);
        blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("showHelpRequest"), 1, 0);
        blSingleton<EpisodeManager>::Instance()->OnNextFrameRefreshNPCs();
    } else if (type == 1) {
        if (blSingleton<EpisodeManager>::Instance()->GetVariable(BlHash("shouldDisplayFriendInSafehouse")) != 1) {
            SetWalkieFriendName(name);
            blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("showHelpRequestAccepted"), 1, 0);
            blSingleton<EpisodeManager>::Instance()->OnNextFrameRefreshNPCs();
        }
    }
}

// 002ffb4c: a gift (0 item, 1 gold, 2 cash): thanks with the sender's text, or the standard one.
void ZFMultiplayer::ProcessGiftMessage(JSONNODE* json, u32 type, u32 sender, const char* text)
{
    char body[0x80];
    char title[0x80];
    bool standard;
    BlStrCpy(title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Thank you!", 0x81), 0x80);
    if (text != nullptr)
        BlStrCpy(body, text, 0x80);
    if (type == 1) {
        JSONNODE* amount = json_get(json, "amount");
        if (amount == nullptr)
            return;
        JSONNODE* name = json_get(json, "title");
        if (name != nullptr)
            BlStrCpy(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(json_as_string(name), 0x81), 0x80);
        u32 gold = json_as_int(amount);
        if (text == nullptr || (text != nullptr && BlStrLen(text) == 0) || BlHash("tapjoy") == sender)
            standard = true;
        else
            standard = false;
        if (standard) {
            BlStrPrintf(__FILE__, __LINE__, body, 0x80,
                blSingleton<blStringManager>::Instance()->GetLocalizedString("You received %u gold!", 0x81), gold);
            AddRichTextIcon(body, 0x80, kZAMF_FontIcon_Gold, 0);
        }
        blSingleton<blPopup>::Instance()->ShowOKPopup(title, body);
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->Reward(DPlayer::kPlayerRewardGold, gold, nullptr);
    } else if (type == 0) {
        JSONNODE* amount = json_get(json, "amount");
        JSONNODE* id;
        if (amount == nullptr || (id = json_get(json, "item_id")) == nullptr)
            return;
        JSONNODE* name = json_get(json, "title");
        if (name != nullptr)
            BlStrCpy(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(json_as_string(name), 0x81), 0x80);
        u32 item = 0;
        u32 count = json_as_int(amount);
        const char* itemName = json_as_string(id);
        if (itemName != nullptr)
            item = BlHash(itemName);
        if (count != 0 && item != 0) {
            if (text == nullptr || (text != nullptr && BlStrLen(text) == 0) || BlHash("tapjoy") == sender)
                standard = true;
            else
                standard = false;
            if (standard)
                BlStrCpy(body, blSingleton<blStringManager>::Instance()->GetLocalizedString("You received an item!", 0x81),
                    0x80);
            blSingleton<blPopup>::Instance()->ShowOKPopup(title, body);
            DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
            LootManager* loot = blSingleton<LootManager>::Instance();
            LootManager::SLoot* container = loot->CreateLootContainer(player->GetSceneObject());
            loot->AddLootItem(container, item, count, 1, 1, player->GetSceneObject()->GetWorldPos(1).x, 0);
        }
    } else if (type == 2) {
        JSONNODE* amount = json_get(json, "amount");
        if (amount == nullptr)
            return;
        JSONNODE* name = json_get(json, "title");
        if (name != nullptr)
            BlStrCpy(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(json_as_string(name), 0x81), 0x80);
        u32 cash = json_as_int(amount);
        if (text == nullptr || (text != nullptr && BlStrLen(text) == 0) || BlHash("tapjoy") == sender)
            standard = true;
        else
            standard = false;
        if (standard) {
            BlStrPrintf(__FILE__, __LINE__, body, 0x80,
                blSingleton<blStringManager>::Instance()->GetLocalizedString("You received %u cash!", 0x81), cash);
            AddRichTextIcon(body, 0x80, kZAMF_FontIcon_Cash, 0);
        }
        blSingleton<blPopup>::Instance()->ShowOKPopup(title, body);
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->Reward(DPlayer::kPlayerRewardCash, cash, nullptr);
    }
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}
