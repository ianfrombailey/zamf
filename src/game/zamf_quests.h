// the quest manager (zamf_quests.cpp): the game side of bl_quests (goals, chat bubbles, quest commands).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_pool.h"
#include "bl_quests.h"
#include "bloo/bl_event.h"
#include "bloo/bl_eventhandler.h"

class TodoHud;
class blSceneObject;
class blLevelObject;
class blTouchEvent;

// raised on the quest manager for todo changes: 2000 goal done, 2001 group created, 2002 group completed, 2003
// group expired, 2004 goal progress. ARM size 0x10.
class ZFQuestEvent : public blEvent {
public:
    // 002cde9c: the goal goes in the user data slot.
    ZFQuestEvent(u32 type, const blQuestTodoGroup* group, const blQuestTodoGoal* goal)
    {
        m_type = type;
        m_pGroup = group;
        m_pUserData = const_cast<blQuestTodoGoal*>(goal);
    }
    // 002cdecc
    ~ZFQuestEvent() {}

    const blQuestTodoGroup* m_pGroup; // 0x0c
};

// one chat bubble. ARM size 0x934.
struct SZFQuestsElement {
    u8 m_pad0[0x10];
    u32 npc;                             // 0x010
    u32 location;                        // 0x014
    u32 entity;                          // 0x018
    const blQuestChatTree* pTree;        // 0x01c
    char text[0x800];                    // 0x020: the localized text, '|' splits it into pages
    u8 m_pad820[0x80];
    u32 numTreeOptions;                  // 0x8a0
    blSceneObject* pBubble;              // 0x8a4: the nine patch
    blSceneObject* pIcon;                // 0x8a8: the exclamation or merchant icon
    char* pages[0x10];                   // 0x8ac
    u32 lastPage;                        // 0x8ec
    u32 page;                            // 0x8f0
    u32 numOptions;                      // 0x8f4
    const blQuestChatOption* options[8]; // 0x8f8: the option buttons' unique ids are these slots' addresses
    int done;                            // 0x918
    int showingText;                     // 0x91c: 1 while the text shows, 0 for the options
    u32 unknown920;                      // 0x920
    s32 unknown924;                      // 0x924
    s32 unknown928;                      // 0x928
    const blQuestChatTree* pNext;        // 0x92c: the chosen option's linked tree
    int pointsLeft;                      // 0x930: the bubble's pointer is on the left
};

class ZFQuests : public blQuestsController, public blEventHandler<32> {
public:
    // a scavenge goal item and its percent chance. ARM size 8.
    struct SScavengeGoalObject {
        u32 item;   // 0x0
        u32 chance; // 0x4
    };

    // saved through the serialization manager. ARM size 0x21c.
    struct SQuestSaveData {
        blGuardedArray<u32, 128> completedGroups; // 0x000
        u32 safeHouseTarget;                      // 0x200
        u32 lootTarget;                           // 0x204
        u32 strangerTarget;                       // 0x208
        u32 objectsLooted;                        // 0x20c
        u32 strangersHelped;                      // 0x210
        u32 numCompletedGroups;                   // 0x214
        u32 goalsCompleted;                       // 0x218
    };

    ZFQuests();
    ~ZFQuests();

    u32 GetTotalNumGoals();
    void SaveQuests();
    void ShelfActiveQuestData();
    void CleanBuffers();
    void LoadQuests(int shelved);
    void ResetQuestData();
    void ClearQuestSaveData();
    void OnConflictingSaveData(blEvent* event);
    void OnConflictingSaveData2(blEvent* event);
    int IsNPCQuestGiver(u32 location, u32 npc);
    const blQuestChatTree* GetChatForRadio(u32 location, u32 npc, u32 entity, blSceneObject* object);
    void CallAccepted(blEvent* event);
    const blQuestChatTree* GetChatForNPC(u32 location, u32 npc, u32 entity, blSceneObject* object,
        const blQuestChatTree* unused);
    void OnAutoOpenChat(blEvent* event);
    void OverwriteChatOption(u32 location, u32 npc, u32 entity, const char* text);
    void BubbleFloatAnimComplete(blEvent* event);
    SZFQuestsElement* CreateChatElement(const blQuestChatTree* tree, int facing, int radio);
    int IsChatValid(SZFQuestsElement* element);
    void ReleaseCurrentChats();
    void ChatBubbleTweenCb(blEvent* event);
    void ChatBubbleTouchUp(blEvent* event);
    void NextPageButtonUp(blEvent* event);
    void ChatOptSelected(SZFQuestsElement* element, u32 option);
    void ChatOptTouchUp(blEvent* event);
    int LoadNewQuestsFile(const char* name);
    void SetHudGoalCompleted(const blQuestTodoGoal* goal, const blQuestTodoGroup* group);
    void EntityKilled(u32 entity);
    void EntityScavenged(u32 entity);
    void EntityFetched(u32 entity);
    void EntityChatted(u32 npc, u32 location);
    void FortifiedLocation(u32 location);
    void EnteredLocation(u32 location);
    void MovePointTouched(u32 location, u32 movePoint);
    void ChatEventFired(u32 event);
    void TaskCompleted(u32 task, u32 marker);
    void SetupSubTree(SZFQuestsElement* element);
    void ChatOptTweenCb(blEvent* event);
    void RemoveElement(SZFQuestsElement* element);
    void ShowHud();
    void HideHud();
    void LoadActiveTodos();
    void AddTodoToHud(const blQuestTodoGroup* group);
    void OnGroupTouchDestroyed(blEvent* event);
    void SetCompletionTargets(u32 safeHouses, u32 loot, u32 strangers);
    u32 GetCompletionPercent();
    int ElementIsMerchant(SZFQuestsElement* element);
    int ElementGivesTodos(SZFQuestsElement* element);
    int CheckTreeForMerchant(const blQuestChatTree* tree);
    int CheckTreeForTodo(const blQuestChatTree* tree);
    void OnSceneCleaned(blEvent* event);
    int IsTodoGroupCreated(const char* name);
    int IsLocationAGoalTarget(u32 location, int* timed);
    bool IsGoalCompleted(const char* group, u32 goal);
    void SetMPTaskCompleted(const char* group, u32 goal);
    void StartMPQuest(const char* name);
    void PostToFacebookCb(blEvent* event);
    void PostToTwitterCb(blEvent* event);
    void ThreadedMPTodoStart(const char* name);
    void SetFetchTarget(u32 item);
    void RemoveFetchTarget(u32 item);
    int IsFetchTarget(blLevelObject* object);
    int IsFetchTarget(u32 item);
    void ClearQuestItems();

    // blQuestsController
    int GetVariableValue(u32 var) override;
    void SetVariableValue(u32 var, int value, int unknown) override;
    int CanSpendFunds(const blQuestReqs* costs) override;
    void HandleInsufficientFunds(const blQuestReqs* costs) override;
    int Spend(const blQuestReqs* costs) override;
    void Reward(u32 count, const blQuestReward* rewards, f32 x) override;
    void TriggerEvent(const blQuestAction* action, int unknown, u32 todoName) override;
    void TodoGroupCreated(const blQuestTodoGroup* group) override;
    void TodoGroupCompleted(const blQuestTodoGroup* group) override;
    void TodoGoalCompleted(u32 name) override;
    void SaveStateNeeded() override;
    void GoalWasCompleted(const blQuestTodoGoal* goal, const blQuestTodoGroup* group, u32 done, u32 total) override;
    void PostToFacebook(const char* text) override;
    void PostToTwitter(const char* text) override;
    void TodoGoalExpired(const blQuestTodoGroup* group, const blQuestTodoGoal* goal) override;
    void TodoGroupExpired(const blQuestTodoGroup* group) override;
    u32 GetSpecialNpcName(u32 id) override;
    u32 GetActiveNpcIndex() override;
    void MakeNpcNameForIndex(u32 index, char* text, u32 size) override;
    void QuestsWereLoaded() override;
    // also overrides blEventHandler<32>::Update (thunk 002d6cd8).
    void Update() override;

    // 000c7a98
    blGuardedArray<SScavengeGoalObject, 4>* GetScavengeGoals() { return &m_scavengeGoals; }
    // 0014a7ac
    TodoHud* GetTodoHud() { return m_pTodoHud; }
    // 001ab010
    const blQuestTodoGroup* GetTodoGroupAtIndex(u32 index) { return BlQuests_GetActiveTodoGroup(m_pQuests, index); }
    // 001ab034
    u32 GetNumActiveTodoGroups() { return BlQuests_GetNumActiveTodoGroups(m_pQuests); }
    // 001ab054
    void ObjectLooted() { m_save.objectsLooted++; }
    // 001ab070
    void* GetQuestHandle() { return m_pQuests; }

    SQuestSaveData m_save;                        // 0x31c
    SQuestSaveData m_shelvedSave;                 // 0x538
    blGuardedArray<u32, 12> m_fetchTargets;       // 0x754
    void* m_pSerialized;                          // 0x784: the last BlQuests_SerializeOut buffer
    void* m_pShelved;                             // 0x788: the shelved quest data
    u32 m_lastEntity;                             // 0x78c: the entity whose chat option was chosen
    blPool<SZFQuestsElement, 32>* m_pElements;    // 0x790
    void* m_pQuests;                              // 0x794: the bl quest handle
    int m_reprocess;                              // 0x798
    int m_refreshLocation;                        // 0x79c
    int m_inChatClick;                            // 0x7a0
    int m_saveDeferred;                           // 0x7a4
    int m_hasCommand;                             // 0x7a8: set from another thread, run by Update
    u32 m_command;                                // 0x7ac
    char m_commandArg[0x80];                      // 0x7b0
    const char* m_pPendingLocation;               // 0x830: entered once the scene is cleaned
    blGuardedArray<SScavengeGoalObject, 4> m_scavengeGoals; // 0x834
    blTouchEvent* m_pTouchEvent;                  // 0x854
    TodoHud* m_pTodoHud;                          // 0x858
};
