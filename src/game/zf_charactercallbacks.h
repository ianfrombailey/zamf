// the character summary web callbacks (zf_charactercallbacks.h, a header of static functions; the instance at
// 002fdf8c is in zf_eventmanager's object).
#pragma once

struct blHttpResponseInfo;
struct blWebRequestUserData;

void L_CharacterSummariesCB(blHttpResponseInfo& response, blWebRequestUserData* userData); // 002fdf8c
// 002fcfb8 (no symbol, name invented): raises ZFGroupEvent 0x1bc7 when the reply has summaries, 0x1bc6 on an error.
void L_GroupCommandCB(blHttpResponseInfo& response, blWebRequestUserData* userData);
// no symbols, names invented from the request that uses them.
void L_EventRankForPlayerCB(blHttpResponseInfo& response, blWebRequestUserData* userData); // 002fdbac
void L_GroupRankForEventCB(blHttpResponseInfo& response, blWebRequestUserData* userData);  // 002fd080
void L_GroupRankingsCB(blHttpResponseInfo& response, blWebRequestUserData* userData);      // 002fd204
void L_RankingsRangeCB(blHttpResponseInfo& response, blWebRequestUserData* userData);      // 002fdd70
void L_JoinGroupCB(blHttpResponseInfo& response, blWebRequestUserData* userData);          // 002fd668
void L_LeaveGroupCB(blHttpResponseInfo& response, blWebRequestUserData* userData);         // 002fcef0
void L_SummariesFromAccountCB(blHttpResponseInfo& response, blWebRequestUserData* userData); // 002fe388
void L_GroupInfoSingleCB(blHttpResponseInfo& response, blWebRequestUserData* userData);   // 002fd904
void L_InvitePlayerCB(blHttpResponseInfo& response, blWebRequestUserData* userData);       // 002fd360
void L_UUIDRankingsCB(blHttpResponseInfo& response, blWebRequestUserData* userData);       // 002fdea0
void L_GroupInfoMultipleCB(blHttpResponseInfo& response, blWebRequestUserData* userData);  // 002fd7cc
void L_RandomGroupSetCB(blHttpResponseInfo& response, blWebRequestUserData* userData);     // 002fda6c
// run35: the group ones assert as zf_groupcallbacks.h (kept here).
void L_CreateGroupCB(blHttpResponseInfo& response, blWebRequestUserData* userData); // 002fd3c8
void L_GroupListCB(blHttpResponseInfo& response, blWebRequestUserData* userData);   // 002fd520
void L_EventScoresCB(blHttpResponseInfo& response, blWebRequestUserData* userData); // 002fe5fc
