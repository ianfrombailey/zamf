// the quest manager: the game side of bl_quests (goals, chat bubbles, quest commands).
#include "zamf_quests.h"
#include "Decomp.h"
#include "achievement_manager.h"
#include "bl_colour.h"
#include "bl_commandbuffer.h"
#include "bl_facebook.h"
#include "bl_mutablebuffer.h"
#include "bl_notifications.h"
#include "bl_web.h"
#include "character_base.h"
#include "customization_manager.h"
#include "decorator_enemy.h"
#include "decorator_friend.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "inventory.h"
#include "loot_manager.h"
#include "object_factory.h"
#include "pet.h"
#include "state_mainmenu.h"
#include "state_summary_new.h"
#include "todo_hud.h"
#include "zamf_dialogs.h"
#include "zamf_utilities.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "zf_eventmanager.h"
#include "zf_multiplayer.h"
#include "zombie_game.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_keyboardmanager.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_statemanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"

#include <cstdlib>
#include <cstring>

// 00410a10..00410a20 (static init 002d818c, after zamf_utilities.h's statics).
static u32 s_questDataID = BlHash("serialization_quest_data");
static u32 s_questDataID2 = BlHash("serialization_quest_data2");
static u32 s_shelvedDataID = BlHash("serialization_shelved_quest_data");
static u32 s_shelvedDataID2 = BlHash("serialization_shelved_quest_data2");
static u32 s_exclamation = BlHash("exclamation");

// the "booze vial" item and the todo group that has the special scavenge goal for it.
static const u32 kBoozeVial = 0x0f2b27e4;
static const u32 kBoozeTodo = 0x9b24b6f7;

static const char* L_Localized(const char* text, u32 size)
{
    return blSingleton<blStringManager>::Instance()->GetLocalizedString(text, size);
}

static void L_RaiseQuestEvent(ZFQuests* quests, u32 type, const blQuestTodoGroup* group,
    const blQuestTodoGoal* goal)
{
    ZFQuestEvent event(type, group, goal);
    quests->RaiseEvent(&event);
}

// clears a scavenge goal slot holding the item.
static void L_ClearScavengeGoal(blGuardedArray<ZFQuests::SScavengeGoalObject, 4>& goals, u32 item)
{
    for (u32 i = 0; i < 4; i++) {
        if (goals[i].item == item) {
            goals[i].item = 0;
            goals[i].chance = 0;
        }
    }
}

// reloads the location now, or once the chat or fight is over.
static void L_ReloadLocation()
{
    blSingleton<LootManager>::Instance()->CollectAll();
    if (blSingleton<zfChatController>::Instance()->IsActive(0) != 0) {
        blSingleton<zfChatController>::Instance()->SetNeedsReloadScene();
    } else if (blSingleton<zfCombatController>::Instance()->IsActive() != 0) {
        blSingleton<zfCombatController>::Instance()->SetNeedsReloadScene();
    } else {
        blSingleton<EpisodeManager>::Instance()->SetInBetweenScenes();
        blSingleton<blTweener>::Instance()
            ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 0xfa,
                (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(blSingleton<EpisodeManager>::Instance(), &EpisodeManager::ReloadAfterDelay, nullptr);
    }
}

// 002cded8
u32 ZFQuests::GetTotalNumGoals()
{
    return BlQuests_GetTotalNumGoals(m_pQuests);
}

// 002cdef8
u32 ZFQuests::GetSpecialNpcName(u32)
{
    return 0;
}

// 002cdf08
u32 ZFQuests::GetActiveNpcIndex()
{
    return 0;
}

// 002cdf14
void ZFQuests::MakeNpcNameForIndex(u32, char*, u32)
{
}

// 002cdf24
void ZFQuests::QuestsWereLoaded()
{
}

// 002d0658
ZFQuests::ZFQuests()
{
    m_pSerialized = nullptr;
    m_pShelved = nullptr;
    m_pElements = new blPool<SZFQuestsElement, 32>();
    m_pQuests = nullptr;
    m_pTodoHud = new TodoHud();
    m_pTouchEvent = new blTouchEvent();
    blSingleton<blHudManager>::Instance()->InitializeHUD(m_pTodoHud);
    m_reprocess = 0;
    m_refreshLocation = 0;
    m_inChatClick = 0;
    m_saveDeferred = 0;
    m_hasCommand = 0;
    m_command = 0;
    BlMemZero(&m_scavengeGoals, 0x20);
    BlMemZero(&m_fetchTargets, 0x30);
    BlMemZero(&m_shelvedSave, 0x21c);
    m_pPendingLocation = nullptr;
    ClearQuestSaveData();
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData(kSerialization_QuestsExt,
        s_questDataID, 1, &m_save, this, &ZFQuests::OnConflictingSaveData);
}

// 002d0824
ZFQuests::~ZFQuests()
{
    BlQuests_Free(m_pQuests);
    SZFQuestsElement* element = nullptr;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element);
        if (element->pBubble != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(element->pBubble);
            element->pBubble = nullptr;
        }
    }
    m_pElements->ReleaseAll();
    if (m_pElements != nullptr) {
        delete m_pElements;
        m_pElements = nullptr;
    }
    if (m_pTouchEvent != nullptr) {
        delete m_pTouchEvent;
        m_pTouchEvent = nullptr;
    }
    if (m_pShelved != nullptr)
        BlMutableBuffer_Destroy(m_pShelved);
    blSingleton<blHudManager>::Instance()->UnloadHUD(m_pTodoHud->GetID());
}

// 002d097c: hands the quest state (and any shelved state) to the save as last minute data.
void ZFQuests::SaveQuests()
{
    if (m_pQuests == nullptr)
        return;
    blSerializeSection section;
    m_pSerialized = BlQuests_SerializeOut(m_pQuests, &section, s_questDataID2);
    blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(section.value1, section.value2, section.size,
        section.data);
    if (m_pShelved != nullptr) {
        u32 size = BlMutableBuffer_GetSize(m_pShelved);
        u8* data = (u8*)BlMutableBuffer_GetData(m_pShelved);
        blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(s_shelvedDataID, 5, size, data);
        blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(s_shelvedDataID2, 5, 0x21c,
            (const u8*)&m_shelvedSave);
    }
}

// 002d0a60: keeps the current quest state aside while an event runs.
void ZFQuests::ShelfActiveQuestData()
{
    blSerializeSection section;
    void* buffer = BlQuests_SerializeOut(m_pQuests, &section, s_shelvedDataID);
    if (m_pShelved == nullptr)
        m_pShelved = BlMutableBuffer_Create(section.size, nullptr);
    else
        BlMutableBuffer_Clear(m_pShelved);
    BlMemCpy(&m_shelvedSave, &m_save, 0x21c);
    BlMutableBuffer_AppendData(m_pShelved, (const u8*)BlMutableBuffer_GetData(buffer), section.size);
}

// 002d0b10
void ZFQuests::CleanBuffers()
{
    if (m_pQuests != nullptr && BlMutableBuffer_GetSize(m_pSerialized) != 0)
        BlMutableBuffer_Clear(m_pSerialized);
}

// 002d0b54: reads the quest state back (the shelved copy when asked and present).
void ZFQuests::LoadQuests(int shelved)
{
    void* data = nullptr;
    u32 id = s_questDataID2;
    if (shelved != 0)
        id = s_shelvedDataID;
    bool fromShelf = false;
    bool loaded = false;
    blSerializeSection section;
    BlMemZero(&section, sizeof(section));
    section.id = 0x54514c42;
    section.value1 = id;
    section.value2 = 5;
    if (m_pShelved == nullptr) {
        u32 size = blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(s_shelvedDataID);
        if (size != 0) {
            void* shelf = malloc(size);
            if (blSingleton<blSerializationManager>::Instance()->GetLastMinuteData(s_shelvedDataID, 5, shelf, this,
                    &ZFQuests::OnConflictingSaveData2) != 0) {
                m_pShelved = BlMutableBuffer_Create(size, nullptr);
                BlMutableBuffer_AppendData(m_pShelved, (const u8*)shelf, size);
            }
            blSingleton<blSerializationManager>::Instance()->GetLastMinuteData(s_shelvedDataID2, 5, &m_shelvedSave,
                this, &ZFQuests::OnConflictingSaveData2);
            if (shelf != nullptr)
                free(shelf);
        }
    }
    if (m_pShelved == nullptr || shelved == 0) {
        if (blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(id) != 0) {
            section.size = blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(id);
            data = malloc(section.size);
            if (blSingleton<blSerializationManager>::Instance()->GetLastMinuteData(id, 5, data, this,
                    &ZFQuests::OnConflictingSaveData2) == 0) {
                if (data != nullptr)
                    free(data);
                return;
            }
            loaded = true;
            section.data = (u8*)data;
        }
    } else {
        fromShelf = true;
        section.size = BlMutableBuffer_GetSize(m_pShelved);
        section.data = (u8*)BlMutableBuffer_GetData(m_pShelved);
        BlMemCpy(&m_save, &m_shelvedSave, 0x21c);
        loaded = true;
    }
    // the read buffer is only freed when the read fails.
    if (loaded && BlQuests_SerializeIn(m_pQuests, &section) != 0 && !fromShelf && data != nullptr)
        free(data);
    LoadActiveTodos();
}

// 002d0e0c
void ZFQuests::ResetQuestData()
{
    BlMemZero(&m_save, 0x21c);
    BlMemZero(&m_scavengeGoals, 0x20);
    BlMemZero(&m_fetchTargets, 0x30);
    if (m_pQuests != nullptr)
        BlQuests_RemoveActiveQuestsOfType(m_pQuests, 0);
    BlQuests_ClearActiveTodoGroups(m_pQuests);
}

// 002d0e78: the same as ResetQuestData.
void ZFQuests::ClearQuestSaveData()
{
    BlMemZero(&m_save, 0x21c);
    BlMemZero(&m_scavengeGoals, 0x20);
    BlMemZero(&m_fetchTargets, 0x30);
    if (m_pQuests != nullptr)
        BlQuests_RemoveActiveQuestsOfType(m_pQuests, 0);
    BlQuests_ClearActiveTodoGroups(m_pQuests);
}

// 002d0ee4
void ZFQuests::OnConflictingSaveData(blEvent*)
{
}

// 002d0ef0
void ZFQuests::OnConflictingSaveData2(blEvent*)
{
}

// 002d0efc
int ZFQuests::IsNPCQuestGiver(u32 location, u32 npc)
{
    const blQuestChatTree* tree = BlQuests_GetActiveQuestForEntity(m_pQuests, location, npc, 0, 0, 0, 1);
    if (tree == nullptr)
        tree = BlQuests_CreateQuestForEntity(m_pQuests, location, npc, 0, 0, 0, 0);
    return CheckTreeForTodo(tree);
}

// 002d0f70: a radio call: the bubble waits hidden in the todo hud until the call is accepted.
const blQuestChatTree* ZFQuests::GetChatForRadio(u32 location, u32 npc, u32 entity, blSceneObject*)
{
    const blQuestChatTree* tree = BlQuests_GetActiveQuestForEntity(m_pQuests, location, npc, 0, entity, 0, 1);
    if (tree == nullptr)
        tree = BlQuests_CreateQuestForEntity(m_pQuests, location, npc, 0, entity, 0, 0);
    if (tree == nullptr)
        return nullptr;
    SZFQuestsElement* element = CreateChatElement(tree, 0, 1);
    if (element == nullptr)
        return nullptr;
    element->location = location;
    element->npc = npc;
    element->entity = entity;
    m_pTodoHud->GetMainPanel()->GetNode()->AddChild(element->pBubble);
    element->pBubble->SetVisible(0);
    m_pTodoHud->ShowCall(this, &ZFQuests::CallAccepted, element);
    return tree;
}

// 002d1084
void ZFQuests::CallAccepted(blEvent* event)
{
    blSingleton<zfChatController>::Instance()->OnRadioChatTouched(static_cast<SZFQuestsElement*>(event->m_pUserData));
}

// 002d10a8: the npc's chat bubble, placed by the player when the npc is the player's child.
const blQuestChatTree* ZFQuests::GetChatForNPC(u32 location, u32 npc, u32 entity, blSceneObject* object,
    const blQuestChatTree*)
{
    const blQuestChatTree* tree = BlQuests_GetActiveQuestForEntity(m_pQuests, location, npc, 0, entity, 0, 1);
    if (tree == nullptr)
        tree = BlQuests_CreateQuestForEntity(m_pQuests, location, npc, 0, entity, 0, 0);
    if (tree == nullptr)
        return nullptr;
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    int facing = object->IsFlippedX();
    if (object->IsParent(player))
        facing = player->IsFlippedX() == 0;
    SZFQuestsElement* element = CreateChatElement(tree, facing, 0);
    if (element == nullptr)
        return nullptr;
    if (object->IsParent(player)) {
        blVec2 position = element->pBubble->blGameObject::GetPosition();
        // both facings use the same offsets.
        if (player->IsFlippedX() == 0) {
            element->pBubble->SetX(position.x - 275.0f);
            element->pBubble->SetY(position.y + 110.0f);
        } else {
            element->pBubble->SetX(position.x - 275.0f);
            element->pBubble->SetY(position.y + 110.0f);
        }
    }
    element->location = location;
    element->npc = npc;
    element->entity = entity;
    object->GetNode()->AddChild(element->pBubble);
    blSingleton<blEffectManager>::Instance()->MakeButtonColoured(object, (u32)-1, (u32)-1,
        blSingleton<zfChatController>::Instance(), &zfChatController::OnNPCTouched, entity, element, 0);
    blSingleton<blEffectManager>::Instance()->MakeButtonColoured(element->pBubble, element->pBubble->GetColour(),
        element->pBubble->GetColour(), blSingleton<zfChatController>::Instance(), &zfChatController::OnNPCTouched,
        entity, element, 0);
    return tree;
}

// 002d1348
void ZFQuests::OnAutoOpenChat(blEvent* event)
{
    blSingleton<zfChatController>::Instance()->OnNPCTouched(static_cast<blEvent*>(event->m_pUserData));
}

// 002d136c: copies the tree and does nothing with the copy.
void ZFQuests::OverwriteChatOption(u32 location, u32 npc, u32 entity, const char*)
{
    blQuestChatTree copy;
    const blQuestChatTree* tree = BlQuests_GetActiveQuestForEntity(m_pQuests, location, npc, 0, entity, 0, 1);
    if (tree != nullptr)
        memcpy(&copy, tree, sizeof(copy));
}

// 002d13cc: the exclamation bubble bobs.
void ZFQuests::BubbleFloatAnimComplete(blEvent* event)
{
    blGameObject* bubble = event->m_pSender;
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(
        static_cast<blSceneObject*>(bubble), 1000, (blTweener::ETweenProgress_Style)0);
    blVec2 position = bubble->blGameObject::GetPosition();
    tween->TweenY(position.y - 10.0f)
        ->SetEffect((blTweener::ETweenEffect_Type)1)
        ->WithCallback(this, &ZFQuests::BubbleFloatAnimComplete, nullptr);
}

// 002d1464: a pooled chat bubble for the tree: gold for todo givers, green for merchants.
SZFQuestsElement* ZFQuests::CreateChatElement(const blQuestChatTree* tree, int facing, int radio)
{
    if (!m_pElements->CanReserve()) {
        BlDebug_PushError((blErrorCode)3, __FILE__, __LINE__, false);
        return nullptr;
    }
    SZFQuestsElement* element = m_pElements->Reserve();
    element->pointsLeft = facing == 0;
    element->pNext = nullptr;
    element->pTree = tree;
    element->numOptions = tree->numOptions;
    if (element->pointsLeft == 0) {
        element->pBubble = blSceneObject::CreateAsNinePatch(BlHash("convbubble_topleft"), BlHash("convbubble_top"),
            BlHash("convbubble_topright"), BlHash("convbubble_left"), BlHash("convbubble_middle"),
            BlHash("convbubble_right"), BlHash("convbubble_bottomleft"), BlHash("convbubble_bottom"),
            BlHash("convbubble_pointer_bottom"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    } else {
        element->pBubble = blSceneObject::CreateAsNinePatch(BlHash("convbubble_topleft"), BlHash("convbubble_top"),
            BlHash("convbubble_topright"), BlHash("convbubble_left"), BlHash("convbubble_middle"),
            BlHash("convbubble_right"), BlHash("convbubble_pointer_bottomleft"), BlHash("convbubble_bottom"),
            BlHash("convbubble_bottomright"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    }
    // the size comes from a static blVec2 (94, 103) at 003c2404.
    element->pBubble->SetWidth(94.0f);
    element->pBubble->SetHeight(103.0f);
    bool givesTodos;
    if (ElementGivesTodos(element) == 0 && element->pTree->unknown38 != s_exclamation)
        givesTodos = false;
    else
        givesTodos = true;
    int merchant = ElementIsMerchant(element);
    if (givesTodos)
        element->pBubble->SetColour(BlColour_FromHexString("ffd200"), (u32)-1);
    if (merchant != 0)
        element->pBubble->SetColour(BlColour_FromHexString("11b873"), (u32)-1);
    element->pBubble->SetUniqueID((u32)(uintptr_t)element->pTree);
    element->pBubble->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    if (element->pTree->unknown34 != 0)
        element->pBubble->SetColour(element->pTree->unknown34, (u32)-1);
    if (radio == 0) {
        element->pBubble->SetPosition(120.0f, -156.0f);
        if (element->pointsLeft == 0 && !element->pBubble->IsFlippedX())
            element->pBubble->FlipX();
    } else {
        element->pBubble->SetPosition(0.0f, 0.0f);
        element->pBubble->SetVisible(0);
    }
    element->pIcon = nullptr;
    if (givesTodos) {
        element->pIcon = blSceneObject::CreateAsSprite(BlHash("conv_exclamation"), kZAMF_UIMaterial,
            GetAtlasForDevice("ui.blta"));
        element->pBubble->GetNode()->AddChild(element->pIcon);
        element->pIcon->SetPosition(-4.0f, -19.0f);
        element->pIcon->FlipY();
        blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(element->pBubble, 1000,
            (blTweener::ETweenProgress_Style)0);
        blVec2 position = element->pBubble->blGameObject::GetPosition();
        tween->TweenY(position.y - 10.0f)
            ->SetEffect((blTweener::ETweenEffect_Type)1)
            ->WithCallback(this, &ZFQuests::BubbleFloatAnimComplete, nullptr);
    }
    if (merchant != 0) {
        element->pIcon = blSceneObject::CreateAsSprite(BlHash("merchant_icon"), kZAMF_UIMaterial,
            GetAtlasForDevice("ui.blta"));
        element->pBubble->GetNode()->AddChild(element->pIcon);
        element->pIcon->SetPosition(0.0f, -29.0f);
        element->pIcon->FlipY();
    }
    element->unknown924 = -1;
    element->unknown928 = -1;
    element->done = 0;
    element->lastPage = 0;
    element->page = 0;
    element->showingText = 1;
    BlStrCpy(element->text, L_Localized(tree->text, 0), sizeof(element->text));
    element->pages[0] = element->text;
    for (char* c = element->text; *c != 0; c++) {
        if (*c == '|') {
            *c = 0;
            element->lastPage++;
            element->pages[element->lastPage] = c + 1;
        }
    }
    for (u32 i = 0; i < tree->numOptions; i++)
        element->options[i] = &tree->options[i];
    element->numTreeOptions = tree->numOptions;
    return element;
}

// 002d1b70
int ZFQuests::IsChatValid(SZFQuestsElement* element)
{
    SZFQuestsElement* it = nullptr;
    do {
        if (!m_pElements->IterationHasNext(it))
            return 0;
        it = m_pElements->IterationNext(it);
    } while (it != element);
    return 1;
}

// 002d1bc8
void ZFQuests::ReleaseCurrentChats()
{
    while (m_pElements->IterationHasNext(nullptr)) {
        SZFQuestsElement* element = m_pElements->IterationNext(nullptr);
        if (element->pBubble != nullptr) {
            blEffectManager* effects = blSingleton<blEffectManager>::Instance();
            effects->RemoveButton(element->pBubble, element->pBubble->GetColour());
            bool parented;
            if (element->pBubble->GetNode() == nullptr || element->pBubble->GetNode()->GetParentNode() == nullptr)
                parented = false;
            else
                parented = true;
            if (parented)
                effects->RemoveButton(element->pBubble->GetNode()->GetParentNode()->GetObject(), (u32)-1);
        }
        m_pElements->Release(element);
        if (element->pBubble != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(element->pBubble);
            element->pBubble = nullptr;
        }
        if (element->pIcon != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(element->pIcon);
            element->pIcon = nullptr;
        }
    }
}

// 002d1d10: the first finished bubble counts as a talk; it goes unless a location refresh keeps it.
void ZFQuests::ChatBubbleTweenCb(blEvent*)
{
    SZFQuestsElement* element = nullptr;
    do {
        if (!m_pElements->IterationHasNext(element))
            return;
        element = m_pElements->IterationNext(element);
    } while (element->done == 0);
    EntityChatted(element->npc, element->location);
    if (m_refreshLocation == 0 || m_reprocess != 0) {
        if (m_pElements->GetNumItems() != 0)
            m_pElements->Release(element);
        if (m_reprocess != 0) {
            m_refreshLocation = 0;
            m_reprocess = 0;
            blSingleton<zfChatController>::Instance()->SetToReprocess();
        }
    } else {
        m_refreshLocation = 0;
        element->done = 0;
        element->showingText = 1;
        blSingleton<zfChatController>::Instance()->SetHasMoreChat();
    }
}

// 002d1e18
void ZFQuests::ChatBubbleTouchUp(blEvent* event)
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0)
        return;
    u32 id = static_cast<blSceneObject*>(event->m_pSender)->GetUniqueID();
    SZFQuestsElement* element = nullptr;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element);
        if (element->done == 0 && (u32)(uintptr_t)element->pTree == id && element->showingText == 1) {
            blSingleton<blEffectManager>::Instance()->RemoveButton(element->pBubble, (u32)-1);
            element->showingText = 0;
        }
    }
}

// 002d1ee0
void ZFQuests::NextPageButtonUp(blEvent* event)
{
    if (event->m_type == 100)
        return;
    SZFQuestsElement* element = nullptr;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element);
        if (element->showingText == 0) {
            if (element->page == element->lastPage)
                return;
            element->page++;
        }
    }
}

// 002d1f70
void ZFQuests::ChatOptSelected(SZFQuestsElement* element, u32 option)
{
    for (u32 i = 0; i < element->numOptions; i++) {
        if (element->showingText != 0 || (u32)(uintptr_t)&element->options[i] != option)
            continue;
        m_lastEntity = element->entity;
        bool clicked;
        if (element->options[i] == nullptr || BlQuests_ClickChatOption(m_pQuests, element->options[i]) == 0)
            clicked = false;
        else
            clicked = true;
        if (clicked) {
            if (element->options[i]->link == nullptr)
                element->pNext = nullptr;
            else
                element->pNext = element->options[i]->link;
            RemoveElement(element);
        } else {
            element->pNext = nullptr;
            blSingleton<zfChatController>::Instance()->CloseChat();
        }
    }
}

// 002d2068: the option buttons' unique ids are the option slots' addresses.
void ZFQuests::ChatOptTouchUp(blEvent* event)
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0)
        return;
    u32 id = static_cast<blSceneObject*>(event->m_pSender)->GetUniqueID();
    m_inChatClick = 1;
    SZFQuestsElement* element = nullptr;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element);
        for (u32 i = 0; i < element->numOptions; i++) {
            if (element->showingText != 0 || (u32)(uintptr_t)&element->options[i] != id)
                continue;
            m_lastEntity = element->entity;
            if (BlQuests_ClickChatOption(m_pQuests, element->options[i]) == 0) {
                element->pNext = nullptr;
                RemoveElement(element);
            } else {
                if (element->options[i]->link == nullptr)
                    element->pNext = nullptr;
                else
                    element->pNext = element->options[i]->link;
                RemoveElement(element);
            }
        }
    }
    m_inChatClick = 0;
    if (m_saveDeferred != 0) {
        m_saveDeferred = 0;
        SaveStateNeeded();
    }
}

// 002d21f0: drops the bubbles and loads another quests file. returns 1 when it failed.
int ZFQuests::LoadNewQuestsFile(const char* name)
{
    // the loop never steps past the first element (it reads the null element), as in the original.
    SZFQuestsElement* element = nullptr;
    while (m_pElements->IterationHasNext(element)) {
        blSingleton<blEffectManager>::Instance()->RemoveButton(element->pBubble, (u32)-1);
        if (element->pBubble != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(element->pBubble);
            element->pBubble = nullptr;
        }
    }
    m_pElements->ReleaseAll();
    // frees the handle only when there is none, as in the original.
    if (m_pQuests == nullptr)
        BlQuests_Free(m_pQuests);
    m_pQuests = BlQuests_Create(name, this);
    return m_pQuests == nullptr;
}

// 002d22b8
void ZFQuests::SetHudGoalCompleted(const blQuestTodoGoal* goal, const blQuestTodoGroup* group)
{
    if (strstr(goal->desc, "[HIDDEN]") != nullptr)
        return;
    BlNotifications_CancelNotification(group->name);
    GetApp()->AbortLocalNotification(group->name);
    L_RaiseQuestEvent(this, 2000, group, goal);
}

// counts one more for a goal in a quest variable named from the group, goal and entity; returns the old count.
static u32 L_GoalVariable(ZFQuests* quests, char* name, u32 size, const char* format, u32 group, const char* goal,
    u32 entity, const char* kind, u32 line)
{
    BlStrPrintf(__FILE__, line, name, size, format, group, BlHash(goal), entity, kind);
    return quests->GetVariableValue(BlHash(name));
}

// 002d2334
void ZFQuests::EntityKilled(u32 entity)
{
    char name[0x80];
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group == nullptr)
            continue;
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestTodoGoal* goal = &group->goals[j];
            bool match;
            if (goal->command->hash == (u32)BlHash("kill") && goal->args[0] == entity)
                match = true;
            else
                match = false;
            if (!match)
                continue;
            u32 kills = L_GoalVariable(this, name, sizeof(name), "%u%u%u%s", group->name, goal->desc, entity,
                "killcount", 0x353);
            if (kills >= goal->args[1])
                continue;
            SetVariableValue(BlHash(name), kills + 1, 0);
            if (goal->args[1] == kills + 1) {
                int state = BlQuests_GoalCompleted(m_pQuests, group, goal);
                if (strstr(goal->desc, "[HIDDEN]") == nullptr && state == 2)
                    SetHudGoalCompleted(goal, group);
            } else {
                L_RaiseQuestEvent(this, 0x7d4, group, goal);
            }
        }
    }
}

// 002d2540
void ZFQuests::EntityScavenged(u32 entity)
{
    char name[0x80];
    char debug[0x80];
    u32 itemCount = 0;
    u32 needed = 0;
    u32 todo = 0;
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group == nullptr)
            continue;
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestTodoGoal* goal = &group->goals[j];
            bool match;
            if (goal->command->hash == (u32)BlHash("scavenge") && goal->args[0] == entity)
                match = true;
            else
                match = false;
            if (!match)
                continue;
            blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_QuestItemPickup.wav"), 0, 1);
            itemCount = L_GoalVariable(this, name, sizeof(name), "%u%u%u%s", group->name, goal->desc, entity,
                "scavenge", 0x38c);
            needed = goal->args[1];
            todo = group->name;
            if (itemCount < goal->args[1]) {
                itemCount++;
                SetVariableValue(BlHash(name), itemCount, 0);
                if (strstr(goal->desc, "[HIDDEN]") == nullptr)
                    L_RaiseQuestEvent(this, 0x7d4, group, goal);
                if (itemCount >= goal->args[1]) {
                    L_ClearScavengeGoal(m_scavengeGoals, goal->args[0]);
                    int state = BlQuests_GoalCompleted(m_pQuests, group, goal);
                    if (strstr(goal->desc, "[HIDDEN]") == nullptr && state == 2)
                        SetHudGoalCompleted(goal, group);
                }
            } else if (entity == kBoozeVial && group->name == kBoozeTodo) {
                // a debug message nobody shows.
                BlStrPrintf(__FILE__, __LINE__, debug, sizeof(debug),
                    "Booze vial collected, itemCount: %u, goal->pParams[1]: %u", itemCount, needed);
            }
        }
    }
    if (entity == kBoozeVial)
        BlStrPrintf(__FILE__, __LINE__, debug, sizeof(debug), "Booze vial collected, itemCount: %u, goal: %u, todo: %u",
            itemCount, needed, todo);
}

// 002d2894: a fetch goal takes the items out of the inventory when it is done.
void ZFQuests::EntityFetched(u32 entity)
{
    char name[0x80];
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group == nullptr)
            continue;
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestTodoGoal* goal = &group->goals[j];
            bool match;
            if (goal->command->hash == (u32)BlHash("fetch") && goal->args[0] == entity)
                match = true;
            else
                match = false;
            if (!match)
                continue;
            blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_QuestItemPickup.wav"), 0, 1);
            u32 fetched = L_GoalVariable(this, name, sizeof(name), "%u%u%u%s", group->name, goal->desc, entity,
                "fetch", 0x3e0);
            if (fetched >= goal->args[1])
                continue;
            fetched++;
            SetVariableValue(BlHash(name), fetched, 0);
            ZFQuestEvent event(0x7d4, group, goal);
            RaiseEvent(&event);
            if (goal->args[1] == fetched) {
                u32 item = goal->args[0];
                L_ClearScavengeGoal(m_scavengeGoals, item);
                DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
                for (u32 k = 0; k < fetched; k++) {
                    blLevelObject* object = (blLevelObject*)player->GetInventory()->GetItemWithID(item, 0);
                    if (object != nullptr) {
                        player->UnEquipItem(object, 4);
                        player->GetInventory()->RemoveItem(object, 1);
                    }
                }
                if (BlQuests_GoalCompleted(m_pQuests, group, goal) == 2)
                    SetHudGoalCompleted(goal, group);
            }
        }
    }
}

// a goal of an active group of the kind with the first argument; completes it.
template <class F> static void L_CompleteGoals(ZFQuests* quests, const char* kind, F matches)
{
    u32 count = BlQuests_GetNumActiveTodoGroups(quests->m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(quests->m_pQuests, i);
        if (group == nullptr)
            continue;
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestTodoGoal* goal = &group->goals[j];
            bool match;
            if (goal->command->hash == (u32)BlHash(kind) && matches(goal))
                match = true;
            else
                match = false;
            if (match && BlQuests_GoalCompleted(quests->m_pQuests, group, goal) == 2)
                quests->SetHudGoalCompleted(goal, group);
        }
    }
}

// 002d2b9c
void ZFQuests::EntityChatted(u32 npc, u32 location)
{
    L_CompleteGoals(this, "talk", [&](const blQuestTodoGoal* goal) {
        return goal->args[0] == npc && (goal->args[1] == location || goal->args[1] == (u32)BlHash("any"));
    });
}

// 002d2cb4
void ZFQuests::FortifiedLocation(u32 location)
{
    L_CompleteGoals(this, "fortify", [&](const blQuestTodoGoal* goal) { return goal->args[0] == location; });
}

// 002d2da0
void ZFQuests::EnteredLocation(u32 location)
{
    L_CompleteGoals(this, "goto_location", [&](const blQuestTodoGoal* goal) { return goal->args[0] == location; });
}

// 002d2e8c
void ZFQuests::MovePointTouched(u32 location, u32 movePoint)
{
    L_CompleteGoals(this, "use_move_point",
        [&](const blQuestTodoGoal* goal) { return goal->args[0] == location && goal->args[1] == movePoint; });
}

// 002d2f88
void ZFQuests::ChatEventFired(u32 event)
{
    L_CompleteGoals(this, "chat_event", [&](const blQuestTodoGoal* goal) { return goal->args[0] == event; });
}

// 002d3074: task goals count each finish; a goal marker of "any" matches every marker.
void ZFQuests::TaskCompleted(u32 task, u32 marker)
{
    char name[0x80];
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group == nullptr)
            continue;
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestTodoGoal* goal = &group->goals[j];
            if (goal->args[1] == (u32)BlHash("any"))
                marker = BlHash("any");
            else if (goal->args[1] != marker)
                continue;
            bool match;
            if (goal->command->hash == (u32)BlHash("task") &&
                (goal->args[0] == task || goal->args[0] == (u32)BlHash("scripted")))
                match = true;
            else
                match = false;
            if (!match)
                continue;
            BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "%u%u%u%u%s", group->name, BlHash(goal->desc), task,
                marker, "task");
            u32 done = GetVariableValue(BlHash(name));
            if (done >= goal->args[2])
                continue;
            SetVariableValue(BlHash(name), done + 1, 0);
            ZFQuestEvent event(0x7d4, group, goal);
            RaiseEvent(&event);
            if (goal->args[2] == done + 1 && BlQuests_GoalCompleted(m_pQuests, group, goal) == 2)
                SetHudGoalCompleted(goal, group);
        }
    }
}

// 002d32e0: shows the chosen option's linked tree in the same bubble.
void ZFQuests::SetupSubTree(SZFQuestsElement* element)
{
    BlStrCpy(element->text, L_Localized(element->pNext->text, 0), sizeof(element->text));
    element->pages[0] = element->text;
    element->lastPage = 0;
    element->page = 0;
    for (char* c = element->text; *c != 0; c++) {
        if (*c == '|') {
            *c = 0;
            element->lastPage++;
            element->pages[element->lastPage] = c + 1;
        }
    }
    blEvent event;
    event.m_pSender = element->pBubble;
    ChatBubbleTweenCb(&event);
    for (u32 i = 0; i < 8; i++)
        element->options[i] = nullptr;
    element->numOptions = element->pNext->numOptions;
    for (u32 i = 0; i < element->numOptions; i++)
        element->options[i] = &element->pNext->options[i];
}

// 002d3450: the first open bubble showing options moves on to its next tree, or the chat closes.
void ZFQuests::ChatOptTweenCb(blEvent*)
{
    SZFQuestsElement* element = nullptr;
    do {
        if (!m_pElements->IterationHasNext(element))
            return;
        element = m_pElements->IterationNext(element);
    } while (element->showingText != 0 || element->done != 0);
    if (element->pNext == nullptr) {
        blSingleton<zfChatController>::Instance()->CloseChat();
        element->done = 1;
    } else {
        SetupSubTree(element);
    }
}

// 002d34e4
void ZFQuests::RemoveElement(SZFQuestsElement*)
{
    ChatOptTweenCb(nullptr);
}

// 002d34fc
void ZFQuests::ShowHud()
{
    m_pTodoHud->Show();
}

// 002d3520
void ZFQuests::HideHud()
{
    m_pTodoHud->Hide();
}

// 002d3544
void ZFQuests::LoadActiveTodos()
{
    HideHud();
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group != nullptr)
            AddTodoToHud(group);
    }
    ShowHud();
}

// 002d35b4: also takes the group's scavenge and fetch items as fetch targets and scavenge goals.
void ZFQuests::AddTodoToHud(const blQuestTodoGroup* group)
{
    for (u32 i = 0; i < group->numGoals; i++) {
        const blQuestTodoGoal* goal = &group->goals[i];
        bool collect;
        if (goal->command->hash == (u32)BlHash("scavenge") || goal->command->hash == (u32)BlHash("fetch"))
            collect = true;
        else
            collect = false;
        if (!collect)
            continue;
        int state = BlQuests_GetGoalState(m_pQuests, group, goal);
        u32 item = goal->args[0];
        for (u32 k = 0; k < 4; k++) {
            bool free;
            if (m_scavengeGoals[k].item == 0 || m_scavengeGoals[k].item == item)
                free = true;
            else
                free = false;
            if (!free)
                continue;
            SetFetchTarget(item);
            if (state != 1) {
                m_scavengeGoals[k].item = item;
                m_scavengeGoals[k].chance = goal->args[2];
                break;
            }
        }
    }
    if (m_pTodoHud->Visible()) {
        m_pTodoHud->ShowUpdate(group, 0, 1);
        m_pTodoHud->RaiseNotice((TodoHud::Notice_Flag)0);
    }
}

// 002d3774
void ZFQuests::OnGroupTouchDestroyed(blEvent* event)
{
    blSingleton<blEffectManager>::Instance()->RemoveButton(static_cast<blSceneObject*>(event->m_pSender), (u32)-1);
}

// 002d379c
void ZFQuests::SetCompletionTargets(u32 safeHouses, u32 loot, u32 strangers)
{
    m_save.lootTarget = loot;
    m_save.safeHouseTarget = safeHouses;
    m_save.strangerTarget = strangers;
}

// 002d37cc: 50% goals, 25% strangers helped, 15% objects looted, 10% safe houses.
u32 ZFQuests::GetCompletionPercent()
{
    f32 goals = (f32)m_save.goalsCompleted / (f32)GetTotalNumGoals() * 50.0f;
    f32 strangers = 1.0f;
    if (m_save.strangerTarget != 0)
        strangers = (f32)m_save.strangersHelped / (f32)m_save.strangerTarget;
    f32 strangerPart = strangers * 25.0f;
    f32 loot = 1.0f;
    if (m_save.lootTarget != 0)
        loot = (f32)m_save.objectsLooted / (f32)m_save.lootTarget;
    f32 lootPart = loot * 15.0f;
    f32 safeHouses = 1.0f;
    if (m_save.safeHouseTarget != 0)
        safeHouses = (f32)blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->safeHouseCount /
                     (f32)m_save.safeHouseTarget;
    f32 safeHousePart = safeHouses * 10.0f;
    return BlRound(goals + strangerPart + lootPart + safeHousePart);
}

// 002d3940
int ZFQuests::ElementIsMerchant(SZFQuestsElement* element)
{
    return CheckTreeForMerchant(element->pTree);
}

// 002d3964
int ZFQuests::ElementGivesTodos(SZFQuestsElement* element)
{
    return CheckTreeForTodo(element->pTree);
}

static int L_CheckTreeForAction(const blQuestChatTree* tree, const char* action)
{
    if (tree == nullptr)
        return 0;
    for (u32 i = 0; i < tree->numOptions; i++) {
        const blQuestChatOption* option = &tree->options[i];
        for (u32 j = 0; j < option->outcome.numActions; j++) {
            if (option->outcome.actions[j].command->hash == (u32)BlHash(action))
                return 1;
        }
        if (L_CheckTreeForAction(option->link, action) != 0)
            return 1;
    }
    return 0;
}

// 002d3988
int ZFQuests::CheckTreeForMerchant(const blQuestChatTree* tree)
{
    return L_CheckTreeForAction(tree, "MERCHANT");
}

// 002d3a40
int ZFQuests::CheckTreeForTodo(const blQuestChatTree* tree)
{
    return L_CheckTreeForAction(tree, "TODO");
}

// 002d3af8
int ZFQuests::GetVariableValue(u32 var)
{
    return blSingleton<EpisodeManager>::Instance()->GetVariable(var);
}

// 002d3b1c
void ZFQuests::SetVariableValue(u32 var, int value, int)
{
    blSingleton<EpisodeManager>::Instance()->SetVariable(var, value, 0);
}

// 002d3b44: the first currency cost decides.
int ZFQuests::CanSpendFunds(const blQuestReqs* costs)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    for (u32 i = 0; i < costs->count; i++) {
        u32 kind = costs->reqs[i].var;
        u32 amount = (u32)costs->reqs[i].min;
        u32 count = (u32)costs->reqs[i].max;
        if (kind == (u32)BlHash("cash"))
            return player->CanSpend(1, amount);
        if (kind == (u32)BlHash("gold"))
            return player->CanSpend(0, amount);
        if (kind == (u32)BlHash("energy"))
            return player->CanSpend(2, amount);
        if (kind == (u32)BlHash("item"))
            return count <= player->GetInventory()->GetNumItemsWithLootID(amount);
    }
    return 1;
}

// 002d3c94: a store popup for the missing currency, or a message for missing items.
void ZFQuests::HandleInsufficientFunds(const blQuestReqs* costs)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blPopup::PopUpInformation info;
    char text[0x100];
    for (u32 i = 0; i < costs->count; i++) {
        u32 kind = costs->reqs[i].var;
        u32 amount = (u32)costs->reqs[i].min;
        u32 needed = (u32)costs->reqs[i].max;
        u32 currency = (u32)-1;
        blPopup::EPopUpType type = blPopup::kPopUpTypeOK;
        if (kind == (u32)BlHash("cash")) {
            if (player->CanSpend(1, amount) == 0) {
                currency = 1;
                type = (blPopup::EPopUpType)0xb;
            }
        } else if (kind == (u32)BlHash("gold")) {
            if (player->CanSpend(0, amount) == 0) {
                currency = 0;
                type = (blPopup::EPopUpType)0xc;
            }
        } else if (kind == (u32)BlHash("energy")) {
            if (player->CanSpend(2, amount) == 0) {
                currency = 2;
                type = (blPopup::EPopUpType)0xd;
            }
        } else if (kind == (u32)BlHash("item")) {
            u32 have = player->GetInventory()->GetNumItemsWithLootID(amount);
            if (have < needed) {
                blLevelObject* item = blSingleton<ObjectFactory>::Instance()->CreateLoot(amount, 0);
                bool goods;
                if (item == nullptr || item->HasComponent(kGoodsComponent_Name) == 0)
                    goods = false;
                else
                    goods = true;
                if (goods) {
                    zamf::SGoodsComponent* attributes =
                        static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name))->GetAttributes();
                    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                        L_Localized("You only have %u %s. You require %u %s to complete this action.", 0x81), have,
                        attributes->description, needed, attributes->description);
                    item->Recycle();
                } else {
                    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                        "You currently do not have the required items for this action.");
                    // the localized string is fetched and not used.
                    L_Localized(text, 0x81);
                }
                blSingleton<blPopup>::Instance()->ShowOKPopup(L_Localized("Missing Required items", 0x81), text);
                return;
            }
            continue;
        }
        if (currency != (u32)-1) {
            blPopup::SetOption1Callback(&info, blSingleton<EpisodeManager>::Instance(),
                &EpisodeManager::OpenInAppStore, nullptr);
            blPopup::SetOption2Callback(&info, blSingleton<EpisodeManager>::Instance(),
                &EpisodeManager::OpenInAppStore, (void*)(uintptr_t)currency);
            blSingleton<blPopup>::Instance()->ShowPopup(type, &info);
            return;
        }
    }
}

// 002d423c: pays every cost; returns whether the last one went through.
int ZFQuests::Spend(const blQuestReqs* costs)
{
    if (CanSpendFunds(costs) == 0)
        return 0;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    int result = 0;
    for (u32 i = 0; i < costs->count; i++) {
        u32 kind = costs->reqs[i].var;
        u32 amount = (u32)costs->reqs[i].min;
        u32 count = (u32)costs->reqs[i].max;
        if (amount == 0) {
            result = 0;
        } else if (kind == (u32)BlHash("cash")) {
            LogPlayerGoalEvent("Chat_SpendCash", "CashCost", kBlFlurryValInt, &amount);
            result = player->Spend(1, amount);
        } else if (kind == (u32)BlHash("gold")) {
            blVec2 touch = blSingleton<blEventManager>::Instance()->GetLastTouchPos();
            blSingleton<EpisodeManager>::Instance()->PurchaseAnim(touch);
            LogPlayerGoalEvent("Chat_SpendStars", "GoldCost", kBlFlurryValInt, &amount);
            result = player->Spend(0, amount);
        } else if (kind == (u32)BlHash("energy")) {
            result = player->Spend(2, amount);
        } else if (kind == (u32)BlHash("item")) {
            blLevelObject* item = (blLevelObject*)player->GetInventory()->GetItemWithID(amount, 0);
            if (item == nullptr) {
                result = 8;
            } else {
                player->UnEquipItem(item, 4);
                player->GetInventory()->RemoveItem(item, count);
                result = 0;
            }
        }
    }
    return result == 0;
}

// 002d4468: drops the rewards as loot by the player (at x, or the player's position when 0).
void ZFQuests::Reward(u32 count, const blQuestReward* rewards, f32 x)
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    f32 dropX = x;
    if (x == 0.0f)
        dropX = scene->GetWorldPos(1).x;
    if (count == 0)
        return;
    LootManager* loot = blSingleton<LootManager>::Instance();
    LootManager::SLoot* container = loot->CreateLootContainer(scene);
    for (u32 i = 0; i < count; i++) {
        u32 kind = rewards[i].values[0];
        u32 amount = rewards[i].values[1];
        u32 times = rewards[i].values[2];
        if (kind == (u32)BlHash("cash")) {
            loot->AddReward(container, DPlayer::kPlayerRewardCash, amount, 1, dropX, 0);
        } else if (kind == (u32)BlHash("gold")) {
            loot->AddReward(container, DPlayer::kPlayerRewardGold, amount, 1, dropX, 0);
        } else if (kind == (u32)BlHash("energy")) {
            loot->AddReward(container, DPlayer::kPlayerRewardEnergy, amount, 1, dropX, 0);
        } else if (kind == (u32)BlHash("xp")) {
            loot->AddReward(container, DPlayer::kPlayerRewardXP, amount, 1, dropX, 0);
        } else if (kind == (u32)BlHash("event")) {
            loot->AddReward(container, DPlayer::kPlayerRewardEvent, amount, 1, dropX, 0);
        } else if (kind == (u32)BlHash("item")) {
            for (u32 k = 0; k < times; k++)
                loot->AddLootItem(container, amount, 1, 1, 1, dropX, 0);
        } else if (kind == (u32)BlHash("customization")) {
            CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
            customizations->RewardCustomization(customizations->FindCustomizationIDByTag(amount));
            blStringManager* strings = blSingleton<blStringManager>::Instance();
            const char* title = strings->GetString(BlHash("customization_unlocked_title"));
            const char* message = strings->GetString(BlHash("customization_unlocked_message"));
            blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetLocalizedString(title, 0x81),
                strings->GetLocalizedString(message, 0x81));
        }
    }
}

// 002d477c: a quest command from a chat option or todo outcome.
void ZFQuests::TriggerEvent(const blQuestAction* action, int, u32 todoName)
{
    u32 command = action->command->hash;
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    if (command == (u32)BlHash("ACTIVATE")) {
        episodes->SetLabel(action->args[0], 1);
        blSingleton<zfChatController>::Instance()->SetToReprocess();
        if (blSingleton<zfChatController>::Instance()->IsActive(0) == 0)
            blSingleton<EpisodeManager>::Instance()->ReprocessLocation();
        m_reprocess = 1;
    } else if (command == (u32)BlHash("DELAYED_ACTIVATE")) {
        episodes->SetLabel(action->args[0], 1);
    } else if (command == (u32)BlHash("DEACTIVATE")) {
        episodes->SetLabel(action->args[0], 0);
        blSingleton<zfChatController>::Instance()->SetToReprocess();
        if (blSingleton<zfChatController>::Instance()->IsActive(0) == 0)
            blSingleton<EpisodeManager>::Instance()->ReprocessLocation();
        m_reprocess = 1;
    } else if (command == (u32)BlHash("LOAD_SCENE")) {
        blSceneObject* scene = episodes->GetCurrentScene();
        if (scene == nullptr) {
            episodes->EnterLocation(episodes->GetActiveEpisodeSaveData()->location, 0, 1, 0);
        } else {
            blSingleton<LootManager>::Instance()->CollectAll();
            blSingleton<zfChatController>::Instance()->InstantCloseChat();
            ReleaseCurrentChats();
            TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
            if (todo != nullptr)
                todo->ClearCalls();
            episodes->CleanPreviousLocation();
            scene->AddEventCallback(2, this, &ZFQuests::OnSceneCleaned, nullptr);
            m_pPendingLocation = action->text;
        }
    } else if (command == (u32)BlHash("RANDOMIZE_MISSION")) {
        episodes->StartRandomMission();
        blSingleton<zfChatController>::Instance()->SetToReprocess();
        blSingleton<EpisodeManager>::Instance()->ReprocessLocation();
    } else if (command == (u32)BlHash("MISSION_REWARD")) {
        episodes->GenerateMissionRewards();
    } else if (command == (u32)BlHash("RELOAD_LOCATION")) {
        L_ReloadLocation();
    } else if (command == (u32)BlHash("REFRESH_LOCATION")) {
        m_refreshLocation = 1;
        blSingleton<zfChatController>::Instance()->SetToReprocess();
        blSingleton<EpisodeManager>::Instance()->ReprocessLocation();
    } else if (command == (u32)BlHash("MERCHANT")) {
        m_refreshLocation = 1;
        blSingleton<zfChatController>::Instance()->SetEnteringStore();
        blSingleton<zfChatController>::Instance()->SetToReprocess();
        episodes->OpenShopMenu(m_lastEntity, action->args[0]);
    } else if (command == (u32)BlHash("FRIEND_NPC")) {
        if (action->args[0] == (u32)BlHash("loot")) {
            blLevelObject* npc = blSingleton<zfChatController>::Instance()->GetActiveChatNPC();
            if (npc != nullptr) {
                blObjComponent* component = npc->GetComponent(kDecoratorComponent_Name);
                CharacterBase* character = component == nullptr ? nullptr : static_cast<CharacterBase*>(component);
                blSingleton<LootManager>::Instance()->GenerateLootForFriend(
                    static_cast<DFriend*>(character->GetHeadDecorator()));
            }
        }
    } else if (command == (u32)BlHash("LOCK_ENEMIES")) {
        DEnemy::SetLocked(1);
    } else if (command == (u32)BlHash("UNLOCK_ENEMIES")) {
        DEnemy::SetLocked(0);
    } else if (command == (u32)BlHash("LOCK_ITEMS")) {
        blSingleton<LootManager>::Instance()->SetLootLock(1);
    } else if (command == (u32)BlHash("UNLOCK_ITEMS")) {
        blSingleton<LootManager>::Instance()->SetLootLock(0);
    } else if (command == (u32)BlHash("TUTORIAL_PASSED")) {
        u32 tutorial = action->args[0];
        u32 flag = 0;
        const char* name = "INVALID_TUTORIAL_EVENT";
        if ((u32)BlHash("energy") == tutorial) {
            name = "Tutorial_Energy_Used";
            flag = 0x80;
        } else if ((u32)BlHash("health") == tutorial) {
            name = "Tutorial_Health_Used";
            flag = 0x40;
        } else if ((u32)BlHash("durability") == tutorial) {
            name = "Tutorial_Repair_Used";
            flag = 0x100;
        } else if ((u32)BlHash("revive") == tutorial) {
            name = "Tutorial_Revive_Used";
            flag = 0x200;
        }
        LogPlayerGoalEvent(name, nullptr, kBlFlurryValInt, nullptr);
        blSingleton<EpisodeManager>::Instance()->CheckTutorialFlag(flag);
    } else if (command == (u32)BlHash("SHOW_TUTORIAL_ARROW") || command == (u32)BlHash("HIDE_TUTORIAL_ARROW")) {
        int show = command == (u32)BlHash("SHOW_TUTORIAL_ARROW");
        u32 uid = 0;
        bool hasUID;
        if (action->args[1] == (u32)BlHash("any") || action->args[1] == (u32)BlHash(""))
            hasUID = false;
        else
            hasUID = true;
        if (hasUID)
            uid = action->args[1];
        blSingleton<EpisodeManager>::Instance()->SetTutorialArrow(action->args[0], uid, show);
    } else if (command == (u32)BlHash("POPUP")) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(L_Localized("ATTENTION", 0x81), L_Localized(action->text, 0x81));
    } else if (command == (u32)BlHash("EPISODE_END")) {
        blSingleton<SummaryStateNew>::Instance()->SetCharacter(blSingleton<EpisodeManager>::Instance()->GetPlayer());
        blSingleton<EpisodeManager>::Instance()->EndEpisode(nullptr);
    } else if (command == (u32)BlHash("EVENT_EPISODE_END")) {
        blGameState* state = episodes->QuitCurrentEpisode(0);
        blSingleton<blStateManager>::Instance()->Clear();
        blSingleton<blStateManager>::Instance()->PushState(state);
        MainMenuState* menu = blSingleton<MainMenuState>::Instance();
        blGameState* menuState = menu != nullptr ? static_cast<blGameState*>(menu) : nullptr;
        if (menuState == state)
            blSingleton<MainMenuState>::Instance()->SetToStartOnEpisodes();
    } else if (command == (u32)BlHash("CHAT_EVENT")) {
        ChatEventFired(action->args[0]);
    } else if (command == (u32)BlHash("PLAY_ANIM") || command == (u32)BlHash("PLAY_PLAYER_ANIM")) {
        bool npc = command == (u32)BlHash("PLAY_ANIM");
        blSceneObject* scene = nullptr;
        if (npc) {
            if (blSingleton<zfChatController>::Instance()->GetActiveChatNPC() == nullptr)
                return;
            scene = blSingleton<zfChatController>::Instance()->GetActiveChatNPC()->GetSceneObject();
        } else {
            DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
            if (player == nullptr)
                return;
            scene = player->GetSceneObject();
        }
        u32 animation = action->args[0];
        bool has;
        if (scene == nullptr || scene->HasAnim(animation) == 0)
            has = false;
        else
            has = true;
        if (!has)
            return;
        u32 mode = action->args[1];
        if ((u32)BlHash("end") == mode) {
            if (npc)
                scene->RemoveEventCallback(0x12c, blSingleton<EpisodeManager>::Instance(),
                    &EpisodeManager::NpcIdleAnimCompleteCallback);
            scene->ClearAnimationQueue();
            scene->SetAnimState((blSceneObject::EBl2DAnim_State)3, animation, 0);
        } else if ((u32)BlHash("loop") == mode) {
            if (npc)
                scene->RemoveEventCallback(0x12c, blSingleton<EpisodeManager>::Instance(),
                    &EpisodeManager::NpcIdleAnimCompleteCallback);
            scene->ClearAnimationQueue();
            scene->SetAnimState(blSceneObject::kBl2DAnimState1, animation, 0);
        } else {
            scene->QueueAnimation(animation, 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
        }
    } else if (command == (u32)BlHash("EP_KICK")) {
        episodes->EP_KICK();
    } else if (command == (u32)BlHash("UNLOCK_QUEST_ITEM")) {
        RemoveFetchTarget(action->args[0]);
    } else if (command == (u32)BlHash("REMOVE_ITEM")) {
        DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
        Inventory* inventory = player->GetInventory();
        for (u32 i = 0; i < action->args[1]; i++) {
            blLevelObject* item = (blLevelObject*)inventory->GetItemWithID(action->args[0], 0);
            if (item == nullptr)
                break;
            player->UnEquipItem(item, 4);
            inventory->RemoveItem(item, 1);
        }
    } else if (command == (u32)BlHash("FETCH") || command == (u32)BlHash("FETCH2") || command == (u32)BlHash("FETCH3") ||
               command == (u32)BlHash("FETCH4")) {
        u32 count = 1;
        if (command == (u32)BlHash("FETCH2"))
            count = 2;
        else if (command == (u32)BlHash("FETCH3"))
            count = 3;
        else if (command == (u32)BlHash("FETCH4"))
            count = 4;
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet() != nullptr)
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet()->Fetch(action->args, count);
    } else if (command == (u32)BlHash("GIVE_PET")) {
        if (Pet::GetPetDataByID(action->args[0]) == nullptr) {
            blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ NOT VALID PET", nullptr);
            return;
        }
        ReleaseCurrentChats();
        blSingleton<EpisodeManager>::Instance()->KillNPCPets();
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->AddPet(action->args[0]) == 0) {
            blPopup::PopUpInformation info;
            BlStrCpy(info.title, L_Localized("Already owned", 0x81), sizeof(info.title));
            BlStrCpy(info.text, L_Localized("You already have this pet!", 0x81), sizeof(info.text));
            blSingleton<blPopup>::Instance()->ShowPopup(blPopup::kPopUpTypeOK, &info);
        } else {
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet()->Place();
            L_ReloadLocation();
            const char* name = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet()->GetBasicData()->name;
            LogPlayerGoalEvent("Chat_BuyPet", "Petname", (BlFlurryValType)0, name);
        }
    } else if (command == (u32)BlHash("SWAP_PET")) {
        ReleaseCurrentChats();
        blSingleton<EpisodeManager>::Instance()->KillNPCPets();
        blSingleton<EpisodeManager>::Instance()->PlayerSwapPet();
        L_ReloadLocation();
    } else if (command == (u32)BlHash("STRANGER_HELPED")) {
        m_save.strangersHelped++;
    } else if (command == (u32)BlHash("ADD_TO_INVENTORY")) {
        blLevelObject* item = blSingleton<ObjectFactory>::Instance()->CreateLoot(action->args[0], 0);
        bool drop;
        if (item == nullptr ||
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()->AddItem(item, 1, 1) == 0)
            drop = true;
        else
            drop = false;
        if (drop) {
            if (item != nullptr)
                item->Recycle();
            LootManager* loot = blSingleton<LootManager>::Instance();
            LootManager::SLoot* container = blSingleton<LootManager>::Instance()->CreateLootContainer(nullptr);
            loot->AddLootItem(container, action->args[0], 1, 1, 1, 0.0f, 0);
        }
    } else if (command == (u32)BlHash("TEXT_REPLY")) {
        ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
        u32 destination = BlHash(multiplayer->GetLastMessageFromUUID());
        if (destination == 0) {
            blSingleton<blPopup>::Instance()->ShowOKPopup(L_Localized("Cant do that now", 0x81),
                L_Localized("this friend isn't on your list", 0x81));
        } else {
            multiplayer->SetTextMessageDestination(destination);
            blSingleton<blKeyboardManager>::Instance()->ShowKeyboard((blKeyboardType)1, 0x80, nullptr, nullptr);
            blSingleton<blKeyboardManager>::Instance()->AddEventCallback(kBlEventKeyboardDismissed, multiplayer,
                &ZFMultiplayer::KeyboardDismissed, nullptr);
        }
    } else if (command == (u32)BlHash("MULTIPLAYER_ACCEPTHELP")) {
        ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
        multiplayer->SendNetworkMessage(1, multiplayer->GetLastMessageFromUUID(), 1);
    } else if (command == (u32)BlHash("MULTIPLAYER_HELPREWARD_FETCH")) {
        ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
        const char* uuid = multiplayer->GetLastMessageFromUUID();
        if (uuid != nullptr) {
            const ZFMultiplayer::SMPPlayerData* data = multiplayer->GetFriendDataByUUIDHash(BlHash(uuid));
            if (data != nullptr) {
                episodes->GetRandomSafehouse();
                episodes->SetVariable(BlHash("randomSafehouseID"), 1, 0);
                multiplayer->UpdateHelpFriendSaveData(data);
            }
        }
    } else if (command == (u32)BlHash("FLURRY")) {
        LogPlayerGoalEvent(action->text, nullptr, kBlFlurryValInt, nullptr);
    } else if (command == (u32)BlHash("NOTIFY")) {
        GetApp()->QueueLocationNotification(todoName, "Hurry up!", action->text, action->args[0]);
    } else if (command == (u32)BlHash("ALLY_NPC") && (u32)BlHash("collect_event_currency") == action->args[0]) {
        blLevelObject* npc = blSingleton<zfChatController>::Instance()->GetActiveChatNPC();
        if (npc != nullptr) {
            blObjComponent* component = npc->GetComponent(kDecoratorComponent_Name);
            CharacterBase* character = component == nullptr ? nullptr : static_cast<CharacterBase*>(component);
            u32 ally = static_cast<DFriend*>(character->GetHeadDecorator())->GetFriendID();
            if (ally == 0) {
                ZFEventManager::STeamAllyData* data =
                    blSingleton<ZFEventManager>::Instance()->GetMaximumCollectableTeamAllyData();
                if (data != nullptr)
                    ally = BlHash(data->playerID);
            }
            if (ally != 0)
                blSingleton<ZFEventManager>::Instance()->CollectFromAlly(ally);
        }
    }
}

// 002d5f64
void ZFQuests::OnSceneCleaned(blEvent*)
{
    if (m_pPendingLocation != nullptr)
        blSingleton<EpisodeManager>::Instance()->EnterLocation(m_pPendingLocation, 0, 1, 0);
}

// 002d5f9c
int ZFQuests::IsTodoGroupCreated(const char* name)
{
    u32 hash = BlHash(name);
    for (u32 i = 0; i < m_save.numCompletedGroups; i++) {
        if (m_save.completedGroups[i] == hash)
            return 1;
    }
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group != nullptr && BlStrnCmp(group->title, name, 0x80) == 0)
            return 1;
    }
    return 0;
}

// 002d6070: whether an open goal points at the location; timed is set for goals with a time limit.
int ZFQuests::IsLocationAGoalTarget(u32 location, int* timed)
{
    int target = 0;
    int count = GetNumActiveTodoGroups();
    for (int i = 0; i < count; i++) {
        const blQuestTodoGroup* group = GetTodoGroupAtIndex(i);
        if (group == nullptr)
            continue;
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestTodoGoal* goal = &group->goals[j];
            if (IsGoalCompleted(group->title, j))
                continue;
            if (goal->unknown38 == location) {
                target = 1;
            } else if (goal->command->hash == (u32)BlHash("goto_location")) {
                if (goal->args[0] == location)
                    target = 1;
            } else if (goal->command->hash == (u32)BlHash("use_move_point")) {
                if (goal->args[0] == location)
                    target = 1;
            } else if (goal->command->hash == (u32)BlHash("talk")) {
                if (goal->args[1] == location)
                    target = 1;
            } else if (goal->command->hash == (u32)BlHash("task") && goal->args[2] == location) {
                target = 1;
            }
            if (goal->unknown30 != 0 && goal->unknown30 != 0xffffffff)
                *timed = 1;
        }
    }
    return target;
}

// 002d6220
bool ZFQuests::IsGoalCompleted(const char* groupName, u32 goal)
{
    u32 hash = BlHash(groupName);
    for (u32 i = 0; i < m_save.completedGroups.GetCapacity(); i++) {
        if (m_save.completedGroups[i] == hash)
            return true;
    }
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    const blQuestTodoGroup* group = nullptr;
    u32 i = 0;
    while (true) {
        if (i >= count)
            return false;
        group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group != nullptr && BlStrnCmp(groupName, group->title, 0x80) == 0)
            break;
        i++;
    }
    return BlQuests_GetGoalState(m_pQuests, group, &group->goals[goal]) == 1;
}

// 002d632c
void ZFQuests::SetMPTaskCompleted(const char* groupName, u32 goalIndex)
{
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group == nullptr || BlStrnCmp(groupName, group->title, 0x80) != 0)
            continue;
        const blQuestTodoGoal* goal = &group->goals[goalIndex];
        if (BlQuests_GetGoalState(m_pQuests, group, goal) == 1)
            return;
        if (BlQuests_GoalCompleted(m_pQuests, group, goal) == 2)
            SetHudGoalCompleted(goal, group);
        blSingleton<blPopup>::Instance()->ShowOKPopup(L_Localized("Goal Completed", 0x81),
            L_Localized("You completed a goal with your friends!", 0x81));
    }
}

// 002d6460
void ZFQuests::StartMPQuest(const char* name)
{
    if (IsTodoGroupCreated(name) != 0)
        return;
    AddTodoToHud(BlQuests_ActivateQuest(m_pQuests, BlHash(name)));
    ShowHud();
    blSingleton<EpisodeManager>::Instance()->RefreshNPCs();
}

// 002d64c4
void ZFQuests::TodoGroupCreated(const blQuestTodoGroup* group)
{
    LogPlayerGoalEvent("Goal_Assigned", "Goal(group) Title", (BlFlurryValType)0, group->title);
    ZFQuestEvent event(0x7d1, group, nullptr);
    RaiseEvent(&event);
    AddTodoToHud(group);
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_QuestAccept.wav"), 0, 0);
    ShowHud();
}

// 002d6564
void ZFQuests::TodoGroupCompleted(const blQuestTodoGroup* group)
{
    LogPlayerGoalEvent("Goal_Complete", "Goal(group) Title", (BlFlurryValType)0, group->title);
    ZFQuestEvent event(0x7d2, group, nullptr);
    RaiseEvent(&event);
    if (group->flag == 0) {
        m_save.completedGroups[m_save.numCompletedGroups++] = group->name;
        blSingleton<EpisodeManager>::Instance()->GetScoringData()->values[0]++;
    }
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ObjectiveComplete_1.wav"), 0, 0);
    for (u32 i = 0; i < group->numGoals; i++) {
        const blQuestTodoGoal* goal = &group->goals[i];
        bool collect;
        if (goal->command->hash == (u32)BlHash("scavenge") || goal->command->hash == (u32)BlHash("fetch"))
            collect = true;
        else
            collect = false;
        if (!collect)
            continue;
        u32 item = goal->args[0];
        RemoveFetchTarget(item);
        L_ClearScavengeGoal(m_scavengeGoals, item);
    }
    blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("complete_mission"));
}

// 002d6754
void ZFQuests::GoalWasCompleted(const blQuestTodoGoal*, const blQuestTodoGroup* group, u32, u32)
{
    TodoGoalCompleted(group->name);
    GetApp()->FlagDirty();
}

// 002d6788
void ZFQuests::TodoGoalCompleted(u32)
{
    m_save.goalsCompleted++;
}

// 002d67a4: a save asked for while an option click runs waits for the click to finish.
void ZFQuests::SaveStateNeeded()
{
    if (m_inChatClick == 0)
        GetApp()->FlagDirty();
    else
        m_saveDeferred = 1;
}

// 002d67d8
void ZFQuests::PostToFacebook(const char* text)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    blPopup::SetOption1Callback(&info, this, &ZFQuests::PostToFacebookCb, nullptr);
    BlStrCpy(info.title, L_Localized("Post to Facebook?", 0x81), 0x20);
    BlStrCpy(info.text, L_Localized(text, 0x81), 0x100);
    blPopup::SetOption1Callback(&info, this, &ZFQuests::PostToTwitterCb, nullptr);
    popup->ShowPopup((blPopup::EPopUpType)1, &info);
}

// 002d6958
void ZFQuests::PostToTwitter(const char* text)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    BlStrCpy(info.title, L_Localized("Post to Twitter?", 0x81), 0x20);
    BlStrCpy(info.text, L_Localized(text, 0x81), 0x100);
    blPopup::SetOption1Callback(&info, this, &ZFQuests::PostToTwitterCb, nullptr);
    popup->ShowPopup((blPopup::EPopUpType)1, &info);
}

// 002d6a90: checks the facebook connection and does nothing with it.
void ZFQuests::PostToFacebookCb(blEvent*)
{
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    BlFacebook_IsConnected(BlWeb_GetFacebookMgr(BlWeb_GetFacebookMgr(web)));
}

// 002d6ac4
void ZFQuests::PostToTwitterCb(blEvent*)
{
}

// 002d6ad0
void ZFQuests::TodoGoalExpired(const blQuestTodoGroup*, const blQuestTodoGoal*)
{
}

// 002d6ae0: an expired group takes its quest items back.
void ZFQuests::TodoGroupExpired(const blQuestTodoGroup* group)
{
    ZFQuestEvent event(0x7d3, group, nullptr);
    RaiseEvent(&event);
    if (group->text60 != nullptr)
        blSingleton<blPopup>::Instance()->ShowOKPopup(L_Localized("Time's Up!", 0x81), L_Localized(group->text60, 0x81));
    for (u32 i = 0; i < group->numGoals; i++) {
        const blQuestTodoGoal* goal = &group->goals[i];
        bool collect;
        if (goal->command->hash == (u32)BlHash("fetch") || goal->command->hash == (u32)BlHash("scavenge"))
            collect = true;
        else
            collect = false;
        if (!collect)
            continue;
        u32 item = goal->args[0];
        L_ClearScavengeGoal(m_scavengeGoals, item);
        DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
        for (u32 k = 0; k < goal->args[1]; k++) {
            blLevelObject* object = (blLevelObject*)player->GetInventory()->GetItemWithID(item, 0);
            if (object != nullptr) {
                player->UnEquipItem(object, 4);
                player->GetInventory()->RemoveItem(object, 1);
            }
        }
    }
}

// 002d6cec (thunk 002d6cd8): expiries, the booze vial goal and the command queued from another thread.
void ZFQuests::Update()
{
    BlQuests_CheckExpiries(m_pQuests);
    u32 count = BlQuests_GetNumActiveTodoGroups(m_pQuests);
    for (u32 i = 0; i < count; i++) {
        const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(m_pQuests, i);
        if (group == nullptr || group->name != kBoozeTodo)
            continue;
        for (u32 j = 0; j < group->numGoals; j++) {
            const blQuestTodoGoal* goal = &group->goals[j];
            bool match;
            if (goal->command->hash == (u32)BlHash("scavenge") && goal->args[0] == kBoozeVial)
                match = true;
            else
                match = false;
            if (!match)
                continue;
            u32 needed = goal->args[1];
            DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
            blLevelObject* item = (blLevelObject*)player->GetInventory()->GetItemWithID(kBoozeVial, 0);
            if (item == nullptr)
                continue;
            if (needed > player->GetInventory()->GetItemData(item)->count)
                continue;
            L_ClearScavengeGoal(m_scavengeGoals, kBoozeVial);
            if (BlQuests_GoalCompleted(m_pQuests, group, goal) == 2)
                SetHudGoalCompleted(goal, group);
        }
    }
    if (m_hasCommand != 0) {
        m_hasCommand = 0;
        if (m_command == (u32)BlHash("STARTMP"))
            StartMPQuest(m_commandArg);
    }
}

// 002d6f1c
void ZFQuests::ThreadedMPTodoStart(const char* name)
{
    m_hasCommand = 1;
    m_command = BlHash("STARTMP");
    BlStrCpy(m_commandArg, name, sizeof(m_commandArg));
}

// 002d6f74
void ZFQuests::SetFetchTarget(u32 item)
{
    u32 i = 0;
    while (true) {
        if (i > 0xb)
            return;
        bool free;
        if (m_fetchTargets[i] == 0 || m_fetchTargets[i] == item)
            free = true;
        else
            free = false;
        if (free)
            break;
        i++;
    }
    m_fetchTargets[i] = item;
}

// 002d6ff4
void ZFQuests::RemoveFetchTarget(u32 item)
{
    for (u32 i = 0; i < 0xc; i++) {
        if (m_fetchTargets[i] == item)
            m_fetchTargets[i] = 0;
    }
}

// 002d7058
int ZFQuests::IsFetchTarget(blLevelObject* object)
{
    if (object == nullptr)
        return 0;
    u32 id = object->GetLootID();
    for (u32 i = 0; i < 0xc; i++) {
        if (m_fetchTargets[i] == id)
            return 1;
    }
    return 0;
}

// 002d70c4
int ZFQuests::IsFetchTarget(u32 item)
{
    for (u32 i = 0; i <= 0xb; i++) {
        if (m_fetchTargets[i] == item)
            return 1;
    }
    return 0;
}

// 002d711c: takes every fetch target item (not weapons or equipment) out of the inventory.
void ZFQuests::ClearQuestItems()
{
    Inventory* inventory = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory();
    for (u32 i = 0; i < 0xc; i++) {
        if (m_fetchTargets[i] == 0)
            continue;
        while (true) {
            blLevelObject* item = (blLevelObject*)inventory->GetItemWithID(m_fetchTargets[i], 0);
            bool remove;
            if (item == nullptr || item->GetMetatype() == kMetatype_Equipment ||
                item->GetMetatype() == kMetatype_Weapon)
                remove = false;
            else
                remove = true;
            if (!remove)
                break;
            inventory->RemoveItem(item, (u32)-1);
        }
    }
}
