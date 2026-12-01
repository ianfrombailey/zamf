#include "bl_quests.h"

#include "bl_dynamicpool.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"

#include <cstdlib>
#include <cstring>

// 'BLQT'
static const u32 kQuestsFileMagic = 0x54514c42;

// a chat tree an entity is offering.
struct SActiveChatTree {
    u32 groupId; // 0x00
    const blQuestChatTree* tree; // 0x04
    u32 treeIndex; // 0x08
    u32 entity; // 0x0c
    u32 id10; // 0x10
    u32 id14; // 0x14
    u32 id18; // 0x18
    s32 chatIndex; // 0x1c: -1 for none

    // 00126758
    ~SActiveChatTree() {}
};
CHECK_SIZE(SActiveChatTree, 0x20);

struct SQuests {
    blQuestsController* controller; // 0x00
    blQuestActiveGroup* active; // 0x04: one per todo
    u32 numActive; // 0x08
    u32 numTodos; // 0x0c
    blQuestTodoGroup* todos; // 0x10
    blDynamicPool<SActiveChatTree, 0xffffffff>* chats; // 0x14
    blStringTable strings; // 0x18
    u32 numChatGroups; // 0x2c
    u32 numCounted; // 0x30
    u32* commandArgs; // 0x34
    blQuestCommand* commands; // 0x38
    u32* actionArgs; // 0x3c
    u32* actionArgs2; // 0x40
    blQuestAction* todoActions; // 0x44
    blQuestAction* expireActions; // 0x48
    blQuestAction* chatActions; // 0x4c
    blQuestVarOp* todoVarOps; // 0x50
    blQuestVarOp* expireVarOps; // 0x54
    blQuestVarOp* chatVarOps; // 0x58
    blQuestReward* todoRewards; // 0x5c
    blQuestReward* expireRewards; // 0x60
    blQuestReward* chatRewards; // 0x64
    blQuestReq* optionReqs; // 0x68
    blQuestReq* treeReqs; // 0x6c
    u32* goalArgs; // 0x70
    u32* goalArgs2; // 0x74
    blQuestCommand* goalCommands; // 0x78
    blQuestTodoGoal* goals; // 0x7c
    blQuestChatOption* options; // 0x80
    blQuestChatTree* trees; // 0x84
    blQuestChatGroup* chatGroups; // 0x88
    void* buffer; // 0x8c: mutable buffer
};
CHECK_OFFSET(SQuests, strings, 0x18);
CHECK_OFFSET(SQuests, numChatGroups, 0x2c);
CHECK_OFFSET(SQuests, buffer, 0x8c);
CHECK_SIZE(SQuests, 0x90);

// the file header: counts of every array, in file order.
enum {
    kHdrCommandArgs,
    kHdrTodoActions,
    kHdrExpireActions,
    kHdrChatActions,
    kHdrCommands,
    kHdrActionArgs,
    kHdrActionArgs2,
    kHdrTodoVarOps,
    kHdrExpireVarOps,
    kHdrChatVarOps,
    kHdrTodoRewards,
    kHdrExpireRewards,
    kHdrChatRewards,
    kHdrOptionReqs,
    kHdrTreeReqs,
    kHdrGoalArgs,
    kHdrGoalArgs2,
    kHdrGoalCommands,
    kHdrGoals,
    kHdrTodos,
    kHdrOptions,
    kHdrTrees,
    kHdrChatGroups,
    kHdrCounted,
    kHdrWords = 0x18,
};

// the file keeps array indices and string offsets where the host keeps pointers. a record is read word by word,
// an index is held in the pointer until the fix up loops.
template <class T> static T* L_IndexPtr(u32 index)
{
    return reinterpret_cast<T*>(static_cast<uintptr_t>(index));
}

template <class T> static u32 L_PtrIndex(T* pointer)
{
    return static_cast<u32>(reinterpret_cast<uintptr_t>(pointer));
}

static void L_Read(const u32*& src, u32& value)
{
    value = *src++;
}

static void L_Read(const u32*& src, s32& value)
{
    value = static_cast<s32>(*src++);
}

template <class T> static void L_Read(const u32*& src, T*& pointer)
{
    pointer = L_IndexPtr<T>(*src++);
}

static void L_Read(const u32*& src, blQuestCommand& item)
{
    L_Read(src, item.hash);
    L_Read(src, item.numArgs);
    L_Read(src, item.args);
}

static void L_Read(const u32*& src, blQuestAction& item)
{
    L_Read(src, item.command);
    L_Read(src, item.args);
    L_Read(src, item.args2);
    L_Read(src, item.text);
}

static void L_Read(const u32*& src, blQuestVarOp& item)
{
    L_Read(src, item.var);
    L_Read(src, item.op);
    L_Read(src, item.value);
}

static void L_Read(const u32*& src, blQuestReward& item)
{
    for (u32 i = 0; i < 3; i++)
        L_Read(src, item.values[i]);
}

static void L_Read(const u32*& src, blQuestReq& item)
{
    L_Read(src, item.var);
    L_Read(src, item.min);
    L_Read(src, item.max);
}

static void L_Read(const u32*& src, blQuestReqs& item)
{
    L_Read(src, item.count);
    L_Read(src, item.reqs);
}

static void L_Read(const u32*& src, blQuestOutcome& item)
{
    L_Read(src, item.numVarOps);
    L_Read(src, item.varOps);
    L_Read(src, item.numRewards);
    L_Read(src, item.rewards);
    L_Read(src, item.text);
    L_Read(src, item.text2);
    L_Read(src, item.numActions);
    L_Read(src, item.actions);
}

static void L_Read(const u32*& src, blQuestTodoGoal& item)
{
    L_Read(src, item.desc);
    L_Read(src, item.command);
    L_Read(src, item.args);
    L_Read(src, item.args2);
    L_Read(src, item.outcome);
    L_Read(src, item.unknown30);
    L_Read(src, item.unknown34);
    L_Read(src, item.unknown38);
}

static void L_Read(const u32*& src, blQuestTodoGroup& item)
{
    L_Read(src, item.name);
    L_Read(src, item.unknown04);
    L_Read(src, item.flag);
    L_Read(src, item.title);
    L_Read(src, item.complete);
    L_Read(src, item.numGoals);
    L_Read(src, item.goals);
    L_Read(src, item.expirySecs);
    L_Read(src, item.expiryAbsolute);
    L_Read(src, item.expire);
    L_Read(src, item.text60);
    L_Read(src, item.unknown64);
    L_Read(src, item.unknown68);
}

static void L_Read(const u32*& src, blQuestChatOption& item)
{
    L_Read(src, item.text);
    L_Read(src, item.reqs);
    L_Read(src, item.outcome);
    L_Read(src, item.tree);
    L_Read(src, item.linkIndex);
    L_Read(src, item.link);
}

static void L_Read(const u32*& src, blQuestChatTree& item)
{
    L_Read(src, item.text);
    L_Read(src, item.text2);
    L_Read(src, item.numOptions);
    L_Read(src, item.options);
    L_Read(src, item.id10);
    L_Read(src, item.id14);
    L_Read(src, item.id18);
    L_Read(src, item.entityType);
    L_Read(src, item.reqs);
    L_Read(src, item.isCall);
    L_Read(src, item.unknown2c);
    L_Read(src, item.priority);
    L_Read(src, item.unknown34);
    L_Read(src, item.unknown38);
}

static void L_Read(const u32*& src, blQuestChatGroup& item)
{
    L_Read(src, item.id);
    L_Read(src, item.numTrees);
    L_Read(src, item.trees);
}

// malloc's count records and reads them (the original mallocs and copies the block).
template <class T> static T* L_ReadArray(const u32*& src, u32 count)
{
    T* items = static_cast<T*>(malloc(count * sizeof(T)));
    for (u32 i = 0; i < count; i++)
        L_Read(src, items[i]);
    return items;
}

template <class T, class B> static void L_FixUp(T*& pointer, B* base)
{
    pointer = &base[L_PtrIndex(pointer)];
}

static void L_FixUpString(SQuests* quests, const char*& text)
{
    text = BlStringTable_RemapString(&quests->strings, text);
}

static void L_FixUpOptionalString(SQuests* quests, const char*& text)
{
    if (text != nullptr)
        text = BlStringTable_RemapString(&quests->strings, text);
}

static void L_FixUpAction(blQuestAction* action, blQuestCommand* commands, u32* args, u32* args2, SQuests* quests)
{
    L_FixUpOptionalString(quests, action->text);
    L_FixUp(action->args, args);
    L_FixUp(action->args2, args2);
    L_FixUp(action->command, commands);
}

// 001220f4
static blQuestTodoGroup* L_FindTodoForName(void* handle, u32 name)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests != nullptr) {
        for (u32 i = 0; i < quests->numTodos; i++) {
            if (quests->todos[i].name == name)
                return &quests->todos[i];
        }
    }
    return nullptr;
}

// 00122150
const blQuestTodoGroup* BlQuests_FindTodoForName(void* quests, u32 name)
{
    return L_FindTodoForName(quests, name);
}

// 0012216c
void* BlQuests_Create(const char* path, blQuestsController* controller)
{
    SQuests* quests = static_cast<SQuests*>(malloc(sizeof(SQuests)));
    if (quests == nullptr)
        return nullptr;
    BlMemZero(quests, sizeof(SQuests));
    quests->controller = controller;
    quests->buffer = BlMutableBuffer_Create(0x400, nullptr);
    if (BlResourceMgr_LoadBlFile(path, kQuestsFileMagic, 10, quests->buffer, nullptr) != kBlErrorSuccess)
        return nullptr;
    const u32* header = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(quests->buffer));
    const u32* src = header + kHdrWords;

    u32* commandArgs = static_cast<u32*>(malloc(header[kHdrCommandArgs] * 4));
    BlMemCpy(commandArgs, src, header[kHdrCommandArgs] * 4);
    src += header[kHdrCommandArgs];
    quests->commandArgs = commandArgs;
    blQuestCommand* commands = L_ReadArray<blQuestCommand>(src, header[kHdrCommands]);
    quests->commands = commands;
    u32* actionArgs = static_cast<u32*>(malloc(header[kHdrActionArgs] * 4));
    BlMemCpy(actionArgs, src, header[kHdrActionArgs] * 4);
    src += header[kHdrActionArgs];
    quests->actionArgs = actionArgs;
    u32* actionArgs2 = static_cast<u32*>(malloc(header[kHdrActionArgs2] * 4));
    BlMemCpy(actionArgs2, src, header[kHdrActionArgs2] * 4);
    src += header[kHdrActionArgs2];
    quests->actionArgs2 = actionArgs2;
    blQuestAction* todoActions = L_ReadArray<blQuestAction>(src, header[kHdrTodoActions]);
    quests->todoActions = todoActions;
    blQuestAction* expireActions = L_ReadArray<blQuestAction>(src, header[kHdrExpireActions]);
    quests->expireActions = expireActions;
    blQuestAction* chatActions = L_ReadArray<blQuestAction>(src, header[kHdrChatActions]);
    quests->chatActions = chatActions;
    blQuestVarOp* todoVarOps = L_ReadArray<blQuestVarOp>(src, header[kHdrTodoVarOps]);
    quests->todoVarOps = todoVarOps;
    blQuestVarOp* expireVarOps = L_ReadArray<blQuestVarOp>(src, header[kHdrExpireVarOps]);
    quests->expireVarOps = expireVarOps;
    blQuestVarOp* chatVarOps = L_ReadArray<blQuestVarOp>(src, header[kHdrChatVarOps]);
    quests->chatVarOps = chatVarOps;
    blQuestReward* todoRewards = L_ReadArray<blQuestReward>(src, header[kHdrTodoRewards]);
    quests->todoRewards = todoRewards;
    blQuestReward* expireRewards = L_ReadArray<blQuestReward>(src, header[kHdrExpireRewards]);
    quests->expireRewards = expireRewards;
    blQuestReward* chatRewards = L_ReadArray<blQuestReward>(src, header[kHdrChatRewards]);
    quests->chatRewards = chatRewards;
    blQuestReq* optionReqs = L_ReadArray<blQuestReq>(src, header[kHdrOptionReqs]);
    quests->optionReqs = optionReqs;
    blQuestReq* treeReqs = L_ReadArray<blQuestReq>(src, header[kHdrTreeReqs]);
    quests->treeReqs = treeReqs;
    u32* goalArgs = static_cast<u32*>(malloc(header[kHdrGoalArgs] * 4));
    BlMemCpy(goalArgs, src, header[kHdrGoalArgs] * 4);
    src += header[kHdrGoalArgs];
    quests->goalArgs = goalArgs;
    u32* goalArgs2 = static_cast<u32*>(malloc(header[kHdrGoalArgs2] * 4));
    BlMemCpy(goalArgs2, src, header[kHdrGoalArgs2] * 4);
    src += header[kHdrGoalArgs2];
    quests->goalArgs2 = goalArgs2;
    blQuestCommand* goalCommands = L_ReadArray<blQuestCommand>(src, header[kHdrGoalCommands]);
    quests->goalCommands = goalCommands;
    blQuestTodoGoal* goals = L_ReadArray<blQuestTodoGoal>(src, header[kHdrGoals]);
    // only the first goal, as in the original.
    goals->unknown34 = 0;
    quests->goals = goals;
    blQuestTodoGroup* todos = L_ReadArray<blQuestTodoGroup>(src, header[kHdrTodos]);
    quests->todos = todos;
    blQuestChatOption* options = L_ReadArray<blQuestChatOption>(src, header[kHdrOptions]);
    quests->options = options;
    blQuestChatTree* trees = L_ReadArray<blQuestChatTree>(src, header[kHdrTrees]);
    quests->trees = trees;
    blQuestChatGroup* chatGroups = L_ReadArray<blQuestChatGroup>(src, header[kHdrChatGroups]);
    quests->numChatGroups = header[kHdrChatGroups];
    quests->chatGroups = chatGroups;
    quests->numCounted = header[kHdrCounted];
    BlStringTable_SerializeIntoNewData(&quests->strings, reinterpret_cast<const u8*>(src), nullptr);

    quests->active = static_cast<blQuestActiveGroup*>(malloc(header[kHdrTodos] * sizeof(blQuestActiveGroup)));
    BlMemZero(quests->active, header[kHdrTodos] * sizeof(blQuestActiveGroup));
    quests->numActive = 0;
    quests->chats = new blDynamicPool<SActiveChatTree, 0xffffffff>(header[kHdrTrees]);

    for (u32 i = 0; i < header[kHdrCommands]; i++)
        L_FixUp(commands[i].args, commandArgs);
    for (u32 i = 0; i < header[kHdrTodoActions]; i++)
        L_FixUpAction(&todoActions[i], commands, actionArgs, actionArgs2, quests);
    for (u32 i = 0; i < header[kHdrExpireActions]; i++)
        L_FixUpAction(&expireActions[i], commands, actionArgs, actionArgs2, quests);
    for (u32 i = 0; i < header[kHdrChatActions]; i++)
        L_FixUpAction(&chatActions[i], commands, actionArgs, actionArgs2, quests);
    for (u32 i = 0; i < header[kHdrGoalCommands]; i++)
        L_FixUp(goalCommands[i].args, commandArgs);
    for (u32 i = 0; i < header[kHdrGoals]; i++) {
        blQuestTodoGoal* goal = &goals[i];
        L_FixUp(goal->command, goalCommands);
        L_FixUp(goal->args, goalArgs);
        L_FixUp(goal->args2, goalArgs2);
        L_FixUp(goal->outcome.actions, todoActions);
        L_FixUp(goal->outcome.rewards, todoRewards);
        L_FixUp(goal->outcome.varOps, todoVarOps);
        L_FixUpOptionalString(quests, goal->outcome.text);
        L_FixUpOptionalString(quests, goal->outcome.text2);
        L_FixUpString(quests, goal->desc);
    }
    for (u32 i = 0; i < header[kHdrTodos]; i++) {
        blQuestTodoGroup* todo = &todos[i];
        L_FixUp(todo->goals, goals);
        L_FixUp(todo->complete.actions, todoActions);
        L_FixUp(todo->complete.rewards, todoRewards);
        L_FixUp(todo->complete.varOps, todoVarOps);
        L_FixUpOptionalString(quests, todo->complete.text);
        L_FixUpOptionalString(quests, todo->complete.text2);
        L_FixUpString(quests, todo->title);
        L_FixUpOptionalString(quests, todo->text60);
        L_FixUp(todo->expire.actions, expireActions);
        L_FixUp(todo->expire.rewards, expireRewards);
        L_FixUp(todo->expire.varOps, expireVarOps);
        L_FixUpOptionalString(quests, todo->expire.text);
        L_FixUpOptionalString(quests, todo->expire.text2);
    }
    quests->numTodos = header[kHdrTodos];
    for (u32 i = 0; i < header[kHdrOptions]; i++) {
        blQuestChatOption* option = &options[i];
        L_FixUp(option->reqs.reqs, optionReqs);
        L_FixUp(option->outcome.actions, chatActions);
        L_FixUp(option->outcome.rewards, chatRewards);
        L_FixUp(option->outcome.varOps, chatVarOps);
        L_FixUpOptionalString(quests, option->outcome.text);
        L_FixUpOptionalString(quests, option->outcome.text2);
        L_FixUpString(quests, option->text);
        if (option->linkIndex == -1)
            option->link = nullptr;
        else
            option->link = &trees[option->linkIndex];
    }
    for (u32 i = 0; i < header[kHdrTrees]; i++) {
        blQuestChatTree* tree = &trees[i];
        L_FixUp(tree->options, options);
        L_FixUp(tree->reqs.reqs, treeReqs);
        L_FixUpString(quests, tree->text);
        L_FixUpString(quests, tree->text2);
        for (u32 j = 0; j < tree->numOptions; j++)
            tree->options[j].tree = tree;
    }
    for (u32 i = 0; i < header[kHdrChatGroups]; i++)
        L_FixUp(chatGroups[i].trees, trees);
    quests->chatGroups = chatGroups;
    quests->numChatGroups = header[kHdrChatGroups];
    BlMutableBuffer_Clear(quests->buffer);
    return quests;
}

// 00123298
void BlQuests_Free(void* handle)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return;
    quests->chats->ReleaseAll();
    if (quests->chats != nullptr)
        delete quests->chats;
    for (u32 i = 0; i < quests->numActive; i++) {
        for (u32 j = 0; j < quests->active[i].numGoals; j++) {
            if (quests->active[i].goals[j].args != nullptr)
                free(quests->active[i].goals[j].args);
        }
        if (quests->active[i].goals != nullptr)
            free(quests->active[i].goals);
    }
    if (quests->active != nullptr)
        free(quests->active);
    BlMutableBuffer_Destroy(quests->buffer);
    BlStringTable_Free(&quests->strings);
    void* arrays[] = {quests->commands,     quests->actionArgs,   quests->actionArgs2,   quests->commandArgs,
                      quests->todoActions,  quests->expireActions, quests->chatActions,  quests->todoVarOps,
                      quests->expireVarOps, quests->chatVarOps,    quests->todoRewards,  quests->expireRewards,
                      quests->chatRewards,  quests->optionReqs,    quests->treeReqs,     quests->goalArgs,
                      quests->goalArgs2,    quests->goalCommands,  quests->goals,        quests->todos,
                      quests->options,      quests->trees,         quests->chatGroups};
    for (void* array : arrays) {
        if (array != nullptr)
            free(array);
    }
    free(quests);
}

// 00123574: every var in its [min, max].
static int L_CheckVarReqs(void* handle, blQuestReqs reqs)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return 0;
    for (u32 i = 0; i < reqs.count; i++) {
        blQuestReq req = reqs.reqs[i];
        int value = quests->controller->GetVariableValue(req.var);
        if (req.min > value || req.max < value)
            return 0;
    }
    return 1;
}

// 00123610: picks one of the best priority non call groups for the entity and offers all its trees.
const blQuestChatTree* BlQuests_CreateQuestForEntity(void* handle, u32 id14, u32 id18, u32 id10, u32 entity,
                                                     u32 entityType, u32 groupId)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    if (BlQuests_GetActiveQuestForEntity(handle, id14, id18, id10, entity, entityType, 1) != nullptr)
        return nullptr;
    blQuestChatGroup* candidates[16];
    u32 numCandidates = 0;
    int best = -999999;
    for (u32 i = 0; i < quests->numChatGroups; i++) {
        blQuestChatGroup* group = &quests->chatGroups[i];
        const blQuestChatTree* tree = group->trees;
        if (tree == nullptr)
            break;
        if (tree->entityType != entityType || tree->isCall != 0 || (id14 != 0 && tree->id14 != id14))
            continue;
        bool mismatch = !(id18 == 0 || tree->id18 == id18 || quests->controller->GetSpecialNpcName(tree->id18) == id18);
        if (mismatch || (id10 != 0 && tree->id10 != id10) || L_CheckVarReqs(handle, tree->reqs) == 0 ||
            (groupId != 0 && group->id != groupId))
            continue;
        best = BlMax(best, group->trees->priority);
        if (best > group->trees->priority)
            continue;
        candidates[numCandidates++] = group;
        if (numCandidates > 15)
            break;
    }
    if (numCandidates == 0)
        return nullptr;
    for (u32 i = 0; i < numCandidates;) {
        if (candidates[i]->trees->priority < best)
            candidates[i] = candidates[--numCandidates];
        else
            i++;
    }
    blQuestChatGroup* group = candidates[BlRandom_NextUInt(0, numCandidates - 1)];
    const blQuestChatTree* result = group->trees;
    for (u32 i = 0; i < group->numTrees; i++) {
        if (quests->chats->CanReserve()) {
            SActiveChatTree chat;
            chat.groupId = group->id;
            chat.tree = &group->trees[i];
            chat.treeIndex = i;
            chat.entity = entity;
            chat.id10 = group->trees[i].id10;
            chat.id14 = group->trees[i].id14;
            chat.id18 = group->trees[i].id18;
            chat.chatIndex = -1;
            quests->chats->Reserve(chat);
        }
    }
    quests->controller->SaveStateNeeded();
    return result;
}

// 001238d8
const blQuestChatTree* BlQuests_GetActiveQuestForEntity(void* handle, u32 id14, u32 id18, u32 id10, u32 entity,
                                                        u32 entityType, int notCalls)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    SActiveChatTree* chat = nullptr;
    if (quests->chats->GetNumItems() == 0)
        return nullptr;
    while (quests->chats->IterationHasNext(chat)) {
        chat = quests->chats->IterationNext(chat);
        if (chat == nullptr || chat->tree->entityType != entityType || (notCalls != 0 && chat->tree->isCall != 0) ||
            (id14 != 0 && chat->tree->id14 != id14))
            continue;
        // the mapped id is the chat's copy, the plain one the tree's.
        bool mismatch = !(id18 == 0 || chat->tree->id18 == id18 || quests->controller->GetSpecialNpcName(chat->id18) == id18);
        if (mismatch || (id10 != 0 && chat->tree->id10 != id10) || (entity != 0 && chat->entity != entity) ||
            L_CheckVarReqs(handle, chat->tree->reqs) == 0)
            continue;
        return chat->tree;
    }
    return nullptr;
}

// 00123a20: the first group that would be offered, without offering it.
const blQuestChatTree* BlQuests_FindQuestForEntity(void* handle, u32 id14, u32 id18, u32 id10, u32 entity,
                                                   u32 entityType)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    const blQuestChatTree* active = BlQuests_GetActiveQuestForEntity(handle, id14, id18, id10, entity, entityType, 1);
    if (active != nullptr)
        return active;
    for (u32 i = 0; i < quests->numChatGroups; i++) {
        const blQuestChatTree* tree = quests->chatGroups[i].trees;
        if (tree == nullptr)
            break;
        if (tree->entityType != entityType || tree->isCall != 0 || (id14 != 0 && tree->id14 != id14))
            continue;
        bool mismatch = !(id18 == 0 || tree->id18 == id18 || quests->controller->GetSpecialNpcName(tree->id18) == id18);
        if (!mismatch && (id10 == 0 || tree->id10 == id10) && L_CheckVarReqs(handle, tree->reqs) != 0)
            return tree;
    }
    return nullptr;
}

// 00123b4c: an active call, else offers every matching call group and returns null.
const blQuestChatTree* BlQuests_FindCall(void* handle, u32 entityType, u32 groupId, u32 entity)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    SActiveChatTree* chat = nullptr;
    if (quests->chats->GetNumItems() != 0) {
        while (quests->chats->IterationHasNext(chat)) {
            chat = quests->chats->IterationNext(chat);
            if (chat->tree->isCall != 0 && L_CheckVarReqs(handle, chat->tree->reqs) != 0 &&
                (entityType == 0 || chat->tree->entityType == entityType) &&
                (groupId == 0 || chat->groupId == groupId))
                return chat->tree;
        }
    }
    for (u32 i = 0; i < quests->numChatGroups; i++) {
        blQuestChatGroup* group = &quests->chatGroups[i];
        const blQuestChatTree* tree = group->trees;
        if (tree == nullptr)
            break;
        if (tree->isCall == 0 || L_CheckVarReqs(handle, tree->reqs) == 0 || tree->entityType != entityType ||
            (groupId != 0 && group->id != groupId))
            continue;
        for (u32 j = 0; j < group->numTrees; j++) {
            if (quests->chats->CanReserve()) {
                SActiveChatTree value;
                value.groupId = group->id;
                value.tree = &group->trees[j];
                value.treeIndex = j;
                value.entity = entity;
                value.id10 = group->trees[j].id10;
                value.id14 = group->trees[j].id14;
                value.id18 = group->trees[j].id18;
                value.chatIndex = -1;
                quests->chats->Reserve(value);
            }
        }
        quests->controller->SaveStateNeeded();
    }
    return nullptr;
}

// 00123d70: searches the linked trees, depth first.
static const blQuestChatTree* L_FindChatForIndex(void* quests, const blQuestChatTree* tree, u32 index)
{
    if (quests == nullptr)
        return nullptr;
    for (u32 i = 0; i < tree->numOptions; i++) {
        const blQuestChatOption* option = &tree->options[i];
        if (option->link == nullptr)
            continue;
        if (static_cast<u32>(option->linkIndex) == index)
            return option->link;
        const blQuestChatTree* found = L_FindChatForIndex(quests, option->link, index);
        if (found != nullptr)
            return found;
    }
    return nullptr;
}

// 00123e20: the tree the chat was left at, else the tree itself.
const blQuestChatTree* BlQuests_CheckForIndexedChat(void* handle, const blQuestChatTree* tree)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    SActiveChatTree* chat = nullptr;
    while (quests->chats->IterationHasNext(chat)) {
        chat = quests->chats->IterationNext(chat);
        if (chat->tree != tree)
            continue;
        const blQuestChatTree* found = L_FindChatForIndex(handle, tree, static_cast<u32>(chat->chatIndex));
        if (found != nullptr)
            return found;
        return tree;
    }
    return tree;
}

// 00123ea4: rewards are not given here.
static void L_HandleOutcome(void* handle, blQuestOutcome outcome)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return;
    for (u32 i = 0; i < outcome.numVarOps; i++) {
        const blQuestVarOp* op = &outcome.varOps[i];
        u32 var = op->var;
        s32 value = op->value;
        if (op->op == 1) {
            quests->controller->SetVariableValue(var, value, 0);
        } else if (op->op == 2) {
            int current = quests->controller->GetVariableValue(var);
            quests->controller->SetVariableValue(var, current + value, 0);
        }
    }
    u32 lastTodo = 0;
    for (u32 i = 0; i < outcome.numActions; i++) {
        const blQuestAction* action = &outcome.actions[i];
        if (action->command->hash != BlHash("TODO")) {
            quests->controller->TriggerEvent(action, 0, lastTodo);
            continue;
        }
        blQuestTodoGroup* todo = L_FindTodoForName(handle, action->args[0]);
        if (todo == nullptr)
            continue;
        blQuestActiveGroup* group = &quests->active[quests->numActive];
        group->todo = todo;
        group->name = todo->name;
        lastTodo = todo->name;
        group->numGoals = 0;
        group->startTime = BlSecondsSince1970(0);
        group->goals = static_cast<blQuestGoalState*>(malloc(todo->numGoals * sizeof(blQuestGoalState)));
        for (u32 j = 0; j < todo->numGoals; j++) {
            blQuestGoalState* state = &group->goals[j];
            const blQuestTodoGoal* goal = &todo->goals[j];
            state->hash = goal->command->hash;
            if (goal->command->hash == BlHash("npc_project"))
                state->npcProjection = static_cast<s32>(quests->controller->GetActiveNpcIndex());
            else
                state->npcProjection = -1;
            state->numArgs = goal->command->numArgs;
            state->completed = 0;
            state->progress = 0;
            state->args = static_cast<u32*>(malloc(goal->command->numArgs * 4));
            BlMemCpy(state->args, goal->args, goal->command->numArgs * 4);
            // an empty loop over the args in the original.
            group->numGoals++;
        }
        quests->numActive++;
        quests->controller->TodoGroupCreated(todo);
        quests->controller->SaveStateNeeded();
    }
    if (outcome.text != nullptr && outcome.text[0] != '\0')
        quests->controller->PostToFacebook(outcome.text);
    if (outcome.text2 != nullptr && outcome.text2[0] != '\0')
        quests->controller->PostToTwitter(outcome.text2);
}

// 00124398: fills %npc_name% from the goal state's projection. the closing '%' is copied too, and the text is
// appended again for every matching goal state, as in the original.
void BlQuests_GetDescWithNpc(void* handle, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal, char* text,
                             u32 size)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    char desc[0x800];
    char result[0x800];
    char name[0x80];
    char key[0x80];
    BlStrCpy(desc, goal->desc, 0x800);
    BlMemZero(result, 0x800);
    char* out = result;
    if (quests == nullptr) {
        BlStrCpy(text, desc, size);
        return;
    }
    blQuestActiveGroup* group = nullptr;
    for (u32 i = 0; i < quests->numActive; i++) {
        if (quests->active[i].todo->name == todo->name)
            group = &quests->active[i];
    }
    if (group == nullptr) {
        BlStrCpy(text, desc, size);
        return;
    }
    for (u32 i = 0; i < group->numGoals; i++) {
        blQuestGoalState* state = &group->goals[i];
        if (state->hash != goal->command->hash)
            continue;
        bool same = true;
        for (u32 j = 0; j < goal->command->numArgs; j++) {
            if (state->args[j] != goal->args[j])
                same = false;
        }
        if (!same)
            continue;
        if (state->npcProjection == -1) {
            BlStrCpy(text, desc, size);
            return;
        }
        for (u32 j = 0; j < strlen(goal->desc); j++) {
            if (goal->desc[j] == '%') {
                if (goal->desc[j + 1] == '%') {
                    *out++ = '%';
                    j++;
                    continue;
                }
                u32 k = 0;
                while (goal->desc[j + k + 1] != '\0' && goal->desc[j + k + 1] != '%') {
                    key[k] = goal->desc[j + k + 1];
                    k++;
                }
                key[k] = '\0';
                j = k + j + 1;
                if (strcmp(key, "npc_name") == 0) {
                    quests->controller->MakeNpcNameForIndex(static_cast<u32>(state->npcProjection), name, 0x80);
                    for (k = 0; name[k] != '\0'; k++)
                        *out++ = name[k];
                }
            }
            *out++ = goal->desc[j];
        }
    }
    BlStrCpy(text, result, size);
}

// 00124734: no check for an unknown name.
const blQuestTodoGroup* BlQuests_ActivateQuest(void* handle, u32 name)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    blQuestTodoGroup* todo = L_FindTodoForName(handle, name);
    blQuestActiveGroup* group = &quests->active[quests->numActive];
    group->todo = todo;
    group->name = todo->name;
    group->numGoals = 0;
    group->startTime = BlSecondsSince1970(0);
    group->goals = static_cast<blQuestGoalState*>(malloc(todo->numGoals * sizeof(blQuestGoalState)));
    for (u32 i = 0; i < todo->numGoals; i++) {
        blQuestGoalState* state = &group->goals[i];
        const blQuestTodoGoal* goal = &todo->goals[i];
        state->hash = goal->command->hash;
        state->numArgs = goal->command->numArgs;
        state->completed = 0;
        state->progress = 0;
        state->args = static_cast<u32*>(malloc(goal->command->numArgs * 4));
        BlMemCpy(state->args, goal->args, goal->command->numArgs * 4);
        group->numGoals++;
    }
    quests->numActive++;
    quests->controller->SaveStateNeeded();
    return todo;
}

// 00124984: goals of the counted todos.
u32 BlQuests_GetTotalNumGoals(void* handle)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return 0;
    u32 total = 0;
    for (u32 i = 0; i < quests->numTodos; i++) {
        if (quests->todos[i].flag == 0)
            total += quests->todos[i].numGoals;
    }
    return total;
}

// 001249ec
const blQuestTodoGroup* BlQuests_GetQuestByID(void* quests, u32 name)
{
    if (quests == nullptr)
        return nullptr;
    if (name == 0)
        return nullptr;
    return L_FindTodoForName(quests, name);
}

// 00124a24: whether other is tree or one it links to.
static int L_FindIfSameTree(void* quests, const blQuestChatTree* tree, const blQuestChatTree* other)
{
    if (quests == nullptr)
        return 0;
    if (tree == other)
        return 1;
    for (u32 i = 0; i < tree->numOptions; i++) {
        if (tree->options[i].link != nullptr && L_FindIfSameTree(quests, tree->options[i].link, other) != 0)
            return 1;
    }
    return 0;
}

// 00124ab8: 0 when the option's reqs fail or are not accepted.
int BlQuests_ClickChatOption(void* handle, const blQuestChatOption* option)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return 0;
    if (option->reqs.count != 0) {
        if (quests->controller->CanSpendFunds(&option->reqs) == 0) {
            quests->controller->HandleInsufficientFunds(&option->reqs);
            return 0;
        }
        if (quests->controller->Spend(&option->reqs) == 0)
            return 0;
    }
    L_HandleOutcome(handle, option->outcome);
    SActiveChatTree* chat = nullptr;
    while (quests->chats->IterationHasNext(chat)) {
        chat = quests->chats->IterationNext(chat);
        if (L_FindIfSameTree(handle, chat->tree, option->tree) == 0)
            continue;
        // a dead end ends the chat, a link keeps it at the linked tree.
        if (option->link == nullptr)
            quests->chats->Release(chat);
        else
            chat->chatIndex = option->linkIndex;
        break;
    }
    quests->controller->SaveStateNeeded();
    return 1;
}

// 00124bec
u32 BlQuests_GetNumActiveTodoGroups(void* handle)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return 0;
    return quests->numActive;
}

// 00124c08
u32 BlQuests_GetTotalQuests(void* handle)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return 0;
    return quests->numChatGroups - quests->numCounted;
}

// 00124c2c: the goal states are not freed.
void BlQuests_ClearActiveTodoGroups(void* handle)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests != nullptr)
        quests->numActive = 0;
}

// 00124c48
const blQuestTodoGroup* BlQuests_GetActiveTodoGroup(void* handle, u32 index)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    if (index < quests->numActive)
        return quests->active[index].todo;
    return nullptr;
}

// the last active group for the todo's name.
static blQuestActiveGroup* L_FindActiveGroup(SQuests* quests, const blQuestTodoGroup* todo)
{
    blQuestActiveGroup* group = nullptr;
    for (u32 i = 0; i < quests->numActive; i++) {
        if (quests->active[i].todo->name == todo->name)
            group = &quests->active[i];
    }
    return group;
}

static bool L_IsSameGoal(const blQuestGoalState* state, const blQuestTodoGoal* goal)
{
    if (state->hash != goal->command->hash)
        return false;
    bool same = true;
    for (u32 i = 0; i < goal->command->numArgs; i++) {
        if (state->args[i] != goal->args[i])
            same = false;
    }
    return same;
}

// 00124c84: 0 no group, 1 already done, 2 done, 3 done and the group collected.
int BlQuests_GoalCompleted(void* handle, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return 0;
    blQuestActiveGroup* group = L_FindActiveGroup(quests, todo);
    if (group == nullptr)
        return 0;
    for (u32 i = 0; i < group->numGoals; i++) {
        if (!L_IsSameGoal(&group->goals[i], goal))
            continue;
        if (group->goals[i].completed == 1)
            return 1;
        group->goals[i].completed = 1;
    }
    u32 done = 0;
    for (u32 i = 0; i < group->numGoals; i++) {
        if (group->goals[i].completed == 1)
            done++;
    }
    L_HandleOutcome(handle, goal->outcome);
    quests->controller->SaveStateNeeded();
    quests->controller->GoalWasCompleted(goal, todo, done, todo->numGoals);
    if (todo->numGoals == done) {
        BlQuests_CollectGroup(handle, todo);
        return 3;
    }
    return 2;
}

// 00124e64: counts one step, completes the goal at target. returns the new progress, -1 if not active.
int BlQuests_ProgressGoalCompleted(void* handle, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal,
                                   u32 target)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return -1;
    blQuestActiveGroup* group = L_FindActiveGroup(quests, todo);
    if (group == nullptr)
        return -1;
    int progress = -1;
    for (u32 i = 0; i < group->numGoals; i++) {
        if (!L_IsSameGoal(&group->goals[i], goal))
            continue;
        if (todo->flag == 0)
            quests->controller->TodoGoalCompleted(group->name);
        group->goals[i].progress++;
        progress = static_cast<int>(group->goals[i].progress);
        if (target <= group->goals[i].progress)
            BlQuests_GoalCompleted(handle, todo, goal);
    }
    quests->controller->SaveStateNeeded();
    return progress;
}

// 00125008: the goal's progress, -1 if not active.
int BlQuests_GetNumGoalsCompleted(void* handle, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests != nullptr) {
        blQuestActiveGroup* group = L_FindActiveGroup(quests, todo);
        if (group != nullptr) {
            for (u32 i = 0; i < group->numGoals; i++) {
                if (L_IsSameGoal(&group->goals[i], goal))
                    return static_cast<int>(group->goals[i].progress);
            }
        }
    }
    return -1;
}

// 00125134: no null check.
void BlQuests_RemoveActiveQuestsOfType(void* handle, u32 entityType)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    bool removed = true;
    while (removed) {
        removed = false;
        SActiveChatTree* chat = nullptr;
        while (quests->chats->IterationHasNext(chat)) {
            chat = quests->chats->IterationNext(chat);
            if (chat->tree != nullptr && chat->tree->entityType == entityType) {
                quests->chats->Release(chat);
                removed = true;
                break;
            }
        }
    }
}

// frees the goal states and empties the group.
static void L_FreeGoals(blQuestActiveGroup* group)
{
    for (u32 i = 0; i < group->numGoals; i++) {
        if (group->goals[i].args != nullptr)
            free(group->goals[i].args);
    }
    if (group->goals != nullptr)
        free(group->goals);
    group->numGoals = 0;
}

// 001251c8: a finished group gives its outcome and is removed; an unfinished one only when expired. the expired
// path takes one off the count even when the group is not found again.
void BlQuests_CollectGroup(void* handle, const blQuestTodoGroup* todo)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (todo == nullptr)
        return;
    blQuestActiveGroup* group = L_FindActiveGroup(quests, todo);
    if (group == nullptr)
        return;
    u32 done = 0;
    for (u32 i = 0; i < group->numGoals; i++) {
        if (group->goals[i].completed == 1)
            done++;
    }
    if (group->todo->numGoals == done) {
        L_HandleOutcome(handle, group->todo->complete);
        L_FreeGoals(group);
        u32 count = quests->numActive;
        quests->numActive--;
        quests->controller->TodoGroupCompleted(group->todo);
        for (u32 i = 0; i < count; i++) {
            if (group->name != quests->active[i].name)
                continue;
            for (u32 j = i; j < count - 1; j++)
                BlMemCpy(&quests->active[j], &quests->active[j + 1], sizeof(blQuestActiveGroup));
            break;
        }
    } else if (BlQuests_SecondsUntilExpiry(handle, group->todo) == 0) {
        L_FreeGoals(group);
        for (u32 i = 0; i < quests->numActive; i++) {
            if (group->name != quests->active[i].name)
                continue;
            for (u32 j = i; j < quests->numActive - 1; j++)
                BlMemCpy(&quests->active[j], &quests->active[j + 1], sizeof(blQuestActiveGroup));
            break;
        }
        quests->numActive--;
    }
    quests->controller->SaveStateNeeded();
}

// 001262b4: the goal's completed flag, 0 if not active.
int BlQuests_GetGoalState(void* handle, const blQuestTodoGroup* todo, const blQuestTodoGoal* goal)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return 0;
    for (u32 i = 0; i < quests->numActive; i++) {
        if (quests->active[i].todo->name != todo->name)
            continue;
        for (u32 j = 0; j < quests->active[i].numGoals; j++) {
            blQuestGoalState* state = &quests->active[i].goals[j];
            if (state->hash != goal->command->hash)
                continue;
            bool same = true;
            for (u32 k = 0; k < state->numArgs; k++) {
                if (state->args[k] != goal->args[k])
                    same = false;
            }
            if (same)
                return static_cast<int>(state->completed);
        }
    }
    return 0;
}

// 001263cc
bool BlQuests_HasRewards(void* quests, const blQuestTodoGroup* todo)
{
    return todo->complete.numRewards != 0;
}

// 001263e8: -1 for no expiry or not active, 0 once expired. no null check.
int BlQuests_SecondsUntilExpiry(void* handle, const blQuestTodoGroup* todo)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (todo->expirySecs == -1)
        return -1;
    if (todo->expiryAbsolute != 0) {
        if (static_cast<u32>(todo->expirySecs) < BlSecondsSince1970(0))
            return 0;
        return todo->expirySecs - static_cast<int>(BlSecondsSince1970(0));
    }
    for (u32 i = 0; i < quests->numActive; i++) {
        blQuestActiveGroup* group = &quests->active[i];
        if (group->todo == todo || group->todo->name == todo->name) {
            if (group->startTime + todo->expirySecs < BlSecondsSince1970(0))
                return 0;
            return static_cast<int>(group->startTime + todo->expirySecs - BlSecondsSince1970(0));
        }
    }
    return -1;
}

// 001264c4: the group after a removed one is skipped this pass, as in the original.
void BlQuests_CheckExpiries(void* handle)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return;
    for (u32 i = 0; i < quests->numActive; i++) {
        blQuestActiveGroup* group = &quests->active[i];
        if (BlQuests_SecondsUntilExpiry(handle, group->todo) != 0)
            continue;
        quests->controller->TodoGroupExpired(group->todo);
        quests->controller->Reward(group->todo->expire.numRewards, group->todo->expire.rewards, 0);
        L_HandleOutcome(handle, group->todo->expire);
        L_FreeGoals(group);
        for (u32 j = i; j < quests->numActive - 1; j++)
            BlMemCpy(&quests->active[j], &quests->active[j + 1], sizeof(blQuestActiveGroup));
        quests->numActive--;
        quests->controller->SaveStateNeeded();
    }
}

// the save section ('BLQT' v5): u32 numActive, u32 numChats, per group a 0x14 record and per goal a 0x18 record plus
// its args, per chat a 0x1c record. groups and goal states are saved raw in the original, pointers included; the
// host writes the low 32 bits of those pointers, which are never read back.
static const u32 kQuestsSaveVersion = 5;

static u32 L_SaveWord(const void* pointer)
{
    return static_cast<u32>(reinterpret_cast<uintptr_t>(pointer));
}

static void L_AppendWords(void* buffer, const u32* words, u32 count)
{
    BlMutableBuffer_AppendData(buffer, reinterpret_cast<const u8*>(words), count * 4);
}

static u32 L_LoadWord(const u8* data, u32 offset)
{
    u32 value;
    BlMemCpy(&value, data + offset, 4);
    return value;
}

// writes the groups and chats; the chat record's last word comes from chatIndex, or 0 where the original leaves it
// uninitialised.
static void L_WriteSave(SQuests* quests, bool withChatIndex)
{
    BlMutableBuffer_Clear(quests->buffer);
    L_AppendWords(quests->buffer, &quests->numActive, 1);
    u32 numChats = 0;
    numChats = quests->chats->GetNumItems();
    L_AppendWords(quests->buffer, &numChats, 1);
    for (u32 i = 0; i < quests->numActive; i++) {
        const blQuestActiveGroup* group = &quests->active[i];
        u32 record[5] = {L_SaveWord(group->todo), group->name, group->numGoals, L_SaveWord(group->goals),
                         group->startTime};
        L_AppendWords(quests->buffer, record, 5);
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestGoalState* state = &group->goals[j];
            u32 goal[6] = {state->hash,     state->numArgs, L_SaveWord(state->args),
                           state->completed, state->progress, static_cast<u32>(state->npcProjection)};
            L_AppendWords(quests->buffer, goal, 6);
            L_AppendWords(quests->buffer, state->args, state->numArgs);
        }
    }
    SActiveChatTree* chat = nullptr;
    for (u32 i = 0; i < quests->chats->GetNumItems(); i++) {
        chat = quests->chats->IterationNext(chat);
        u32 record[7] = {chat->groupId, chat->treeIndex, chat->entity, chat->id10, chat->id14, chat->id18,
                         withChatIndex ? static_cast<u32>(chat->chatIndex) : 0};
        L_AppendWords(quests->buffer, record, 7);
    }
}

static void L_FreeActive(SQuests* quests)
{
    if (quests->numActive == 0)
        return;
    for (u32 i = 0; i < quests->numActive; i++) {
        blQuestActiveGroup* group = &quests->active[i];
        for (u32 j = 0; j < group->numGoals; j++) {
            if (group->goals[j].args != nullptr)
                free(group->goals[j].args);
        }
        if (group->goals != nullptr)
            free(group->goals);
    }
}

// reads one saved goal state at offset and returns the offset after it.
static u32 L_ReadGoalState(blQuestGoalState* state, const u8* data, u32 offset)
{
    u32 numArgs = L_LoadWord(data, offset + 4);
    state->hash = L_LoadWord(data, offset);
    state->numArgs = numArgs;
    state->args = static_cast<u32*>(malloc(numArgs * 4));
    state->completed = L_LoadWord(data, offset + 0xc);
    state->progress = L_LoadWord(data, offset + 0x10);
    state->npcProjection = static_cast<s32>(L_LoadWord(data, offset + 0x14));
    BlMemCpy(state->args, data + offset + 0x18, numArgs * 4);
    return offset + 0x18 + numArgs * 4;
}

// fills a chat from a saved record; word 3 (id10) is not read back.
static void L_ReadChat(SActiveChatTree* chat, const blQuestChatGroup* group, const u8* data, u32 offset)
{
    chat->tree = &group->trees[L_LoadWord(data, offset + 4)];
    chat->groupId = L_LoadWord(data, offset);
    chat->treeIndex = L_LoadWord(data, offset + 4);
    chat->entity = L_LoadWord(data, offset + 8);
    chat->id14 = L_LoadWord(data, offset + 0x10);
    chat->id18 = L_LoadWord(data, offset + 0x14);
    chat->chatIndex = static_cast<s32>(L_LoadWord(data, offset + 0x18));
}

// the last chat group with the id.
static blQuestChatGroup* L_FindChatGroup(SQuests* quests, u32 id)
{
    blQuestChatGroup* group = nullptr;
    for (u32 i = 0; i < quests->numChatGroups; i++) {
        if (quests->chatGroups[i].id == id)
            group = &quests->chatGroups[i];
    }
    return group;
}

// 001254dc: the counts are read as bytes. a missing todo drops every group and does not advance; a missing chat
// group or a full pool does not advance either.
blErrorCode BlQuests_SerializeIn(void* handle, const blSerializeSection* section)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr || section == nullptr)
        return kBlErrorBadHandle;
    if (section->id != kQuestsFileMagic)
        return kBlErrorBadDataCode;
    if (section->value2 < kQuestsSaveVersion)
        return kBlErrorBadVersion;
    L_FreeActive(quests);
    const u8* data = section->data;
    quests->numActive = data[0];
    u8 numChats = data[4];
    u32 offset = 8;
    for (u32 i = 0; i < quests->numActive; i++) {
        u32 record = offset;
        blQuestTodoGroup* todo = L_FindTodoForName(handle, L_LoadWord(data, record + 4));
        if (todo == nullptr) {
            L_FreeActive(quests);
            quests->numActive = 0;
            continue;
        }
        blQuestActiveGroup* group = &quests->active[i];
        group->todo = todo;
        group->name = todo->name;
        group->startTime = L_LoadWord(data, record + 0x10);
        group->numGoals = L_LoadWord(data, record + 8);
        offset += 0x14;
        group->goals = static_cast<blQuestGoalState*>(malloc(todo->numGoals * sizeof(blQuestGoalState)));
        for (u32 j = 0; j < L_LoadWord(data, record + 8); j++)
            offset = L_ReadGoalState(&group->goals[j], data, offset);
    }
    for (u32 i = 0; i < numChats; i++) {
        if (!quests->chats->CanReserve())
            continue;
        SActiveChatTree chat;
        BlMemZero(&chat, sizeof(chat));
        chat.groupId = L_LoadWord(data, offset);
        blQuestChatGroup* group = L_FindChatGroup(quests, L_LoadWord(data, offset));
        if (group != nullptr && L_LoadWord(data, offset + 4) < group->numTrees) {
            L_ReadChat(&chat, group, data, offset);
            quests->chats->Reserve(chat);
            offset += 0x1c;
        }
    }
    quests->controller->QuestsWereLoaded();
    return kBlErrorSuccess;
}

// 00125a30: returns the buffer the section points into.
void* BlQuests_SerializeOut(void* handle, blSerializeSection* section, u32 value)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr)
        return nullptr;
    L_WriteSave(quests, false);
    section->id = kQuestsFileMagic;
    section->value1 = value;
    section->value2 = kQuestsSaveVersion;
    section->size = BlMutableBuffer_GetSize(quests->buffer);
    section->data = BlMutableBuffer_GetData(quests->buffer);
    return quests->buffer;
}

// 00125c3c
blErrorCode BlQuests_SerializeOut(void* handle, blSerializeWriter* writer)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr || writer == nullptr)
        return kBlErrorBadHandle;
    L_WriteSave(quests, true);
    blSerializeSection section;
    section.id = kQuestsFileMagic;
    section.value1 = 0;
    section.value2 = kQuestsSaveVersion;
    section.size = BlMutableBuffer_GetSize(quests->buffer);
    section.data = BlMutableBuffer_GetData(quests->buffer);
    BlSerializeWriter_AddSection(writer, &section);
    BlMutableBuffer_Clear(quests->buffer);
    return kBlErrorSuccess;
}

// 00125e68: as the section version without the checks for a missing todo, chat group or a full pool. the reader is
// not used.
blErrorCode BlQuests_SerializeIn(void* handle, blSerializeReader* reader, const blSerializeSection* section)
{
    SQuests* quests = static_cast<SQuests*>(handle);
    if (quests == nullptr || reader == nullptr || section == nullptr)
        return kBlErrorBadHandle;
    if (section->id != kQuestsFileMagic)
        return kBlErrorBadDataCode;
    if (section->value2 < kQuestsSaveVersion)
        return kBlErrorBadVersion;
    L_FreeActive(quests);
    const u8* data = section->data;
    quests->numActive = data[0];
    u8 numChats = data[4];
    u32 offset = 8;
    for (u32 i = 0; i < quests->numActive; i++) {
        u32 record = offset;
        blQuestTodoGroup* todo = L_FindTodoForName(handle, L_LoadWord(data, record + 4));
        blQuestActiveGroup* group = &quests->active[i];
        group->todo = todo;
        group->name = todo->name;
        group->startTime = L_LoadWord(data, record + 0x10);
        group->numGoals = L_LoadWord(data, record + 8);
        offset += 0x14;
        group->goals = static_cast<blQuestGoalState*>(malloc(todo->numGoals * sizeof(blQuestGoalState)));
        for (u32 j = 0; j < L_LoadWord(data, record + 8); j++)
            offset = L_ReadGoalState(&group->goals[j], data, offset);
    }
    for (u32 i = 0; i < numChats; i++) {
        SActiveChatTree chat;
        BlMemZero(&chat, sizeof(chat));
        blQuestChatGroup* group = L_FindChatGroup(quests, L_LoadWord(data, offset));
        L_ReadChat(&chat, group, data, offset);
        quests->chats->Reserve(chat);
        offset += 0x1c;
    }
    quests->controller->QuestsWereLoaded();
    return kBlErrorSuccess;
}
