// quests: todo groups with goals, and chat trees for npcs, loaded from a 'BLQT' file. from bl_quests.cpp.
#pragma once

#include "bl_serializer.h"

// a command name with its arguments.
struct blQuestCommand {
    u32 hash; // 0x0
    u32 numArgs; // 0x4
    u32* args; // 0x8
};
CHECK_SIZE(blQuestCommand, 0xc);

struct blQuestAction {
    const blQuestCommand* command; // 0x0
    u32* args; // 0x4
    u32* args2; // 0x8
    const char* text; // 0xc
};
CHECK_SIZE(blQuestAction, 0x10);

// op 1 sets the var, op 2 adds to it.
struct blQuestVarOp {
    u32 var; // 0x0
    u32 op; // 0x4
    s32 value; // 0x8
};
CHECK_SIZE(blQuestVarOp, 0xc);

// handed to the controller as is.
struct blQuestReward {
    u32 values[3]; // 0x0
};
CHECK_SIZE(blQuestReward, 0xc);

// var in [min, max].
struct blQuestReq {
    u32 var; // 0x0
    s32 min; // 0x4
    s32 max; // 0x8
};
CHECK_SIZE(blQuestReq, 0xc);

struct blQuestReqs {
    u32 count; // 0x0
    const blQuestReq* reqs; // 0x4
};

struct blQuestOutcome {
    u32 numVarOps; // 0x00
    const blQuestVarOp* varOps; // 0x04
    u32 numRewards; // 0x08
    const blQuestReward* rewards; // 0x0c
    const char* text; // 0x10
    const char* text2; // 0x14
    u32 numActions; // 0x18
    const blQuestAction* actions; // 0x1c
};
CHECK_SIZE(blQuestOutcome, 0x20);

struct blQuestTodoGoal {
    const char* desc; // 0x00
    const blQuestCommand* command; // 0x04
    u32* args; // 0x08
    u32* args2; // 0x0c
    blQuestOutcome outcome; // 0x10
    u32 unknown30; // 0x30
    u32 unknown34; // 0x34: zeroed on the first goal at load
    u32 unknown38; // 0x38
};
CHECK_SIZE(blQuestTodoGoal, 0x3c);

struct blQuestTodoGroup {
    u32 name; // 0x00: hash
    u32 unknown04; // 0x04
    u32 flag; // 0x08: 0 = counted
    const char* title; // 0x0c
    blQuestOutcome complete; // 0x10
    u32 numGoals; // 0x30
    blQuestTodoGoal* goals; // 0x34
    s32 expirySecs; // 0x38: -1 for none
    u32 expiryAbsolute; // 0x3c
    blQuestOutcome expire; // 0x40
    const char* text60; // 0x60
    u32 unknown64; // 0x64
    u32 unknown68; // 0x68
};
CHECK_SIZE(blQuestTodoGroup, 0x6c);

struct blQuestChatTree;

struct blQuestChatOption {
    const char* text; // 0x00
    blQuestReqs reqs; // 0x04
    blQuestOutcome outcome; // 0x0c
    const blQuestChatTree* tree; // 0x2c: the tree holding it
    s32 linkIndex; // 0x30: -1 for none
    const blQuestChatTree* link; // 0x34
};
CHECK_SIZE(blQuestChatOption, 0x38);

struct blQuestChatTree {
    const char* text; // 0x00
    const char* text2; // 0x04
    u32 numOptions; // 0x08
    blQuestChatOption* options; // 0x0c
    u32 id10; // 0x10
    u32 id14; // 0x14
    u32 id18; // 0x18
    u32 entityType; // 0x1c
    blQuestReqs reqs; // 0x20
    u32 isCall; // 0x28
    u32 unknown2c; // 0x2c
    s32 priority; // 0x30
    u32 unknown34; // 0x34
    u32 unknown38; // 0x38
};
CHECK_SIZE(blQuestChatTree, 0x3c);

struct blQuestChatGroup {
    u32 id; // 0x0
    u32 numTrees; // 0x4
    blQuestChatTree* trees; // 0x8
};
CHECK_SIZE(blQuestChatGroup, 0xc);

// a goal of an active group.
struct blQuestGoalState {
    u32 hash; // 0x00: the goal command
    u32 numArgs; // 0x04
    u32* args; // 0x08
    u32 completed; // 0x0c
    u32 progress; // 0x10
    s32 npcProjection; // 0x14: -1 for none
};
CHECK_SIZE(blQuestGoalState, 0x18);

struct blQuestActiveGroup {
    const blQuestTodoGroup* todo; // 0x00
    u32 name; // 0x04
    u32 numGoals; // 0x08
    blQuestGoalState* goals; // 0x0c
    u32 startTime; // 0x10
};
CHECK_SIZE(blQuestActiveGroup, 0x14);

// the game side of quests (ZFQuests); names from the binary. slot offsets from the arm vtable.
class blQuestsController {
public:
    virtual int GetVariableValue(u32 var) = 0; // 0x00
    virtual void SetVariableValue(u32 var, int value, int unknown) = 0; // 0x04
    virtual int CanSpendFunds(const blQuestReqs* reqs) = 0; // 0x08
    virtual void HandleInsufficientFunds(const blQuestReqs* reqs) = 0; // 0x0c
    virtual int Spend(const blQuestReqs* reqs) = 0; // 0x10
    virtual void Reward(u32 count, const blQuestReward* rewards, f32 scale) = 0; // 0x14
    virtual void TriggerEvent(const blQuestAction* action, int unknown, u32 todoName) = 0; // 0x18
    virtual void TodoGroupCreated(const blQuestTodoGroup* todo) = 0; // 0x1c
    virtual void TodoGroupCompleted(const blQuestTodoGroup* todo) = 0; // 0x20
    virtual void TodoGoalCompleted(u32 name) = 0; // 0x24
    virtual void SaveStateNeeded() = 0; // 0x28
    virtual void GoalWasCompleted(const blQuestTodoGoal* goal, const blQuestTodoGroup* todo, u32 done, u32 total) = 0; // 0x2c
    virtual void PostToFacebook(const char* text) = 0; // 0x30
    virtual void PostToTwitter(const char* text) = 0; // 0x34
    virtual void TodoGoalExpired(const blQuestTodoGroup* todo, const blQuestTodoGoal* goal) = 0; // 0x38
    virtual void TodoGroupExpired(const blQuestTodoGroup* todo) = 0; // 0x3c
    virtual u32 GetSpecialNpcName(u32 id) = 0; // 0x40
    virtual u32 GetActiveNpcIndex() = 0; // 0x44
    virtual void MakeNpcNameForIndex(u32 projection, char* text, u32 size) = 0; // 0x48
    virtual void QuestsWereLoaded() = 0; // 0x4c
};

const blQuestTodoGroup* BlQuests_FindTodoForName(void* quests, u32 name);
void* BlQuests_Create(const char* path, blQuestsController* controller);
void BlQuests_Free(void* quests);
const blQuestChatTree* BlQuests_CreateQuestForEntity(void* quests, u32 id14, u32 id18, u32 id10, u32 entity,
                                                     u32 entityType, u32 groupId);
const blQuestChatTree* BlQuests_GetActiveQuestForEntity(void* quests, u32 id14, u32 id18, u32 id10, u32 entity,
                                                        u32 entityType, int notCalls);
const blQuestChatTree* BlQuests_FindQuestForEntity(void* quests, u32 id14, u32 id18, u32 id10, u32 entity,
                                                   u32 entityType);
const blQuestChatTree* BlQuests_FindCall(void* quests, u32 entityType, u32 groupId, u32 entity);
const blQuestChatTree* BlQuests_CheckForIndexedChat(void* quests, const blQuestChatTree* tree);
void BlQuests_GetDescWithNpc(void* quests, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal, char* text,
                             u32 size);
const blQuestTodoGroup* BlQuests_ActivateQuest(void* quests, u32 name);
u32 BlQuests_GetTotalNumGoals(void* quests);
const blQuestTodoGroup* BlQuests_GetQuestByID(void* quests, u32 name);
int BlQuests_ClickChatOption(void* quests, const blQuestChatOption* option);
u32 BlQuests_GetNumActiveTodoGroups(void* quests);
u32 BlQuests_GetTotalQuests(void* quests);
void BlQuests_ClearActiveTodoGroups(void* quests);
const blQuestTodoGroup* BlQuests_GetActiveTodoGroup(void* quests, u32 index);
int BlQuests_GoalCompleted(void* quests, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal);
int BlQuests_ProgressGoalCompleted(void* quests, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal,
                                   u32 target);
int BlQuests_GetNumGoalsCompleted(void* quests, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal);
void BlQuests_RemoveActiveQuestsOfType(void* quests, u32 type);
void BlQuests_CollectGroup(void* quests, const blQuestTodoGroup* todo);
blErrorCode BlQuests_SerializeIn(void* quests, const blSerializeSection* section);
void* BlQuests_SerializeOut(void* quests, blSerializeSection* section, u32 value);
blErrorCode BlQuests_SerializeOut(void* quests, blSerializeWriter* writer);
blErrorCode BlQuests_SerializeIn(void* quests, blSerializeReader* reader, const blSerializeSection* section);
int BlQuests_GetGoalState(void* quests, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal);
bool BlQuests_HasRewards(void* quests, const blQuestTodoGroup* todo);
int BlQuests_SecondsUntilExpiry(void* quests, const blQuestTodoGroup* todo);
void BlQuests_CheckExpiries(void* quests);
