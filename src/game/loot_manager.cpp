#include "loot_manager.h"

#include "bl_func.h"
#include "episode_manager.h"
#include "global.h"
#include "bloo/bl_eventhandler.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"
#include "bloo/bl_scenenode.h"
#include "inventory.h"
#include "object_factory.h"
#include "zamf_utilities.h"
#include "achievement_manager.h"
#include "bloo/bl_effectmanager.h"
#include "decorator_friend.h"
#include "zf_multiplayer.h"
#include "bl_random.h"
#include "location_manager.h"
#include "zamf_quests.h"
#include "zf_combatcontroller.h"
#include "zf_chatcontroller.h"
#include "zf_eventmanager.h"
#include "bl_commandbuffer.h"
#include "bloo/bl_soundmanager.h"

#include <new>

static u32 s_lootItem = BlHash("loot_item");                          // 0040f1bc
static u32 s_lootContainer = BlHash("loot_container");                // 0040f1c0
static u32 s_reAddLootContainer = BlHash("re_add_loot_container");    // 0040f1c4
static u32 s_serializationLootData = BlHash("serialization_loot_data"); // 0040f1c8
static u32 s_lootSpawnInterval = 200;                                 // 003fe924: ms between queued spawns

// 001ed9ec
LootManager::SLoot::SLoot()
{
    // the queue constructor (001f1608) clears it; bl_queue.h has none
    queue.Clear();
}

// 001eda0c
LootManager::LootManager()
{
    m_pLoot = nullptr;
    m_save.count = 0;
    m_summaryCount = 0;
    m_save.locked = 0;
    void* memory = operator new(sizeof(SLoot));
    BlMemZero(memory, sizeof(SLoot));
    m_pLoot = new (memory) SLoot;
    m_pLoot->rewardCount = 0;
    m_pLoot->nextSpawnTime = 0;
    m_pLoot->pRoot = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(s_lootContainer);
    m_pLoot->pRoot->SetPersistent(1);
    m_bounceCount = 0;
    m_pBounceObject = nullptr;
    m_inScene = 0;
}

// 001edae8
void LootManager::Init()
{
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<SLootSaveData, LootManager>(
        kSerialization_LootExt, s_serializationLootData, 2, &m_save, this, &LootManager::OnConflictingSaveData);
}

// 001edb4c
LootManager::SLoot::~SLoot()
{
}

// 001edb6c
LootManager::~LootManager()
{
    for (u32 i = 0; i < m_pLoot->rewardCount; i++) {
        if (m_pLoot->rewards[i].type == 4)
            continue;
        if (m_pLoot->rewards[i].pShadow != nullptr && m_pLoot->rewards[i].pShadow->GetLevelObject() != nullptr) {
            static_cast<blLevelObject*>(m_pLoot->rewards[i].pShadow->GetLevelObject())->Recycle();
        } else if (m_pLoot->rewards[i].pShadow != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pLoot->rewards[i].pShadow);
            m_pLoot->rewards[i].pShadow = nullptr;
        }
        if (m_pLoot->rewards[i].pObject != nullptr && m_pLoot->rewards[i].pObject->GetLevelObject() != nullptr) {
            static_cast<blLevelObject*>(m_pLoot->rewards[i].pObject->GetLevelObject())->Recycle();
        } else if (m_pLoot->rewards[i].pObject != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pLoot->rewards[i].pObject);
            m_pLoot->rewards[i].pObject = nullptr;
        }
    }
    OnCollectAllComplete(nullptr);
    m_pLoot->queue.Clear();
    if (m_pLoot->pRoot != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pLoot->pRoot);
        m_pLoot->pRoot = nullptr;
    }
    if (m_pLoot != nullptr) {
        delete m_pLoot;
        m_pLoot = nullptr;
    }
}

// 001eddfc
void LootManager::OnConflictingSaveData(blEvent* event)
{
    blSerializationEvent* serialization = static_cast<blSerializationEvent*>(event);
    if (serialization->m_pSection->value2 == 1) {
        // a version 1 save has the same rewards; the word after them (the summary count) is cleared
        void* destination = serialization->m_pUserData;
        BlMemCpy(destination, serialization->m_pSection->data, sizeof(SLootSaveData));
        if (destination == &m_save)
            m_summaryCount = 0;
    }
}

// 001ede3c
void LootManager::OnContainerDestroyed(blEvent* event)
{
    if (event->m_pSender == m_pLoot->pContainer) {
        m_pLoot->pRoot->RemoveConstraint(m_pLoot->pContainer->GetUniqueID());
        m_pLoot->pContainer = nullptr;
    }
}

// 001ede88: the loot bounces in the current scene, or in the object when there is none and it has a
// bouncingicons_marker.
LootManager::SLoot* LootManager::CreateLootContainer(blSceneObject* object)
{
    blSceneObject* container = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (container == nullptr && object->GetBl2DSceneFrame(BlHash("bouncingicons_marker")) != nullptr) {
        m_inScene = 1;
        container = object;
    }
    if (m_pLoot->pContainer != nullptr)
        m_pLoot->pContainer->RemoveEventCallback<LootManager>(1, this, &LootManager::OnContainerDestroyed);
    m_pLoot->pContainer = container;
    if (container != nullptr) {
        container->AddEventCallback<LootManager>(1, this, &LootManager::OnContainerDestroyed, nullptr);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(container,
            BlHash("bouncingicons_marker"), m_pLoot->pRoot);
        m_pLoot->pRoot->RemoveConstraint(container->GetUniqueID());
        m_pLoot->pRoot->AddConstraint(container->GetUniqueID(), 4);
    }
    return m_pLoot;
}

// 001edfcc
void LootManager::AddReward(SLoot* loot, DPlayer::EPlayerReward_Type type, u32 amount, int save, f32 x, u32 delay)
{
    if (amount == 0)
        return;
    SLootData data;
    data.isReward = 1;
    data.id = type;
    data.amount = amount;
    data.unknown0C = 0;
    if (save != 0) {
        if (m_save.count < 0x80) {
            m_save.rewards[m_save.count].type = type;
            m_save.rewards[m_save.count].amount = amount;
            m_save.count++;
        } else {
            blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ CRASH AVOIDED",
                "D_ Couldn't add item loot to the container. Something didn't cleaning stuff out of the loot "
                "container");
        }
    }
    data.x = x;
    loot->queue.Push(data);
    if (delay != 0 && m_pLoot->queue.GetNumItems() == 1)
        loot->nextSpawnTime = BlGetTimeInMs(1) + delay;
}

// 001ee874
void LootManager::OnShadowDestroyed(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay<LootManager>(this, &LootManager::OnTouchReward, event->m_pSender);
}

// 001ee8b8
void LootManager::OnObjectDestroyed(blEvent* event)
{
    if (m_pLoot == nullptr)
        return;
    for (u32 i = 0; i < m_pLoot->rewardCount; i++) {
        if (m_pLoot->rewards[i].pObject == event->m_pSender) {
            m_pLoot->rewards[i].pObject = nullptr;
            return;
        }
    }
}

// 001ee93c
void LootManager::AddDirectToSummaryLoot(u32 unknown0, u32 unknown4)
{
    u32 index = m_summaryCount++;
    m_summary[index].unknown0 = unknown0;
    m_summary[index].unknown4 = unknown4;
}

// 001ee988: no room check, unlike AddReward (faithful).
void LootManager::AddLootItem(SLoot* loot, u32 item, u32 count, int save, int unknown, f32 x, u32 delay)
{
    if (count == 0)
        return;
    SLootData data;
    data.isReward = 0;
    data.id = item;
    data.amount = count;
    if (save != 0) {
        m_save.rewards[m_save.count].type = 4;
        m_save.rewards[m_save.count].amount = item;
        m_save.count++;
    }
    data.x = x;
    data.unknown0C = unknown;
    loot->queue.Push(data);
    if (delay != 0 && m_pLoot->queue.GetNumItems() == 1)
        loot->nextSpawnTime = BlGetTimeInMs(1) + delay;
}

// 001efc60: every queued and spawned reward is collected at once. outside a marker scene items are saved to the
// location instead (an hour); the smoke of each plays out and OnCollectAllComplete cleans up after the longest.
void LootManager::CollectAll()
{
    SLocationSaveData* location;
    if (m_inScene == 0) {
        blSingleton<LocationManager>::Instance();
        location = LocationManager::GetActiveLocationSaveData();
    } else {
        location = nullptr;
    }
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    f32 frames = 0.0f;
    blSingleton<blTimer>::Instance()->RemoveDelay<LootManager>(this);
    while (m_pLoot->queue.Peek() != nullptr) {
        SLootData* data = m_pLoot->queue.Peek();
        if (data->isReward != 0)
            SpawnReward(m_pLoot, static_cast<DPlayer::EPlayerReward_Type>(data->id), data->amount, data->x);
        else
            SpawnLootItem(m_pLoot, data->id, data->amount, data->unknown0C, data->x);
        m_pLoot->queue.Pop();
    }
    for (u32 i = 0; i < m_pLoot->rewardCount; i++) {
        SReward* reward = &m_pLoot->rewards[i];
        if (reward == nullptr || reward->pObject == nullptr)
            continue;
        if (reward->type == 4)
            RemoveSavedLoot(static_cast<DPlayer::EPlayerReward_Type>(reward->type), reward->id);
        else
            RemoveSavedLoot(static_cast<DPlayer::EPlayerReward_Type>(reward->type), reward->amount);
        reward->pObject->RemoveAllRegisteredParents();
        blSceneObject* object = reward->pObject;
        if (reward->type == 4) {
            if (reward->pObject->GetLevelObject() == nullptr)
                continue;
            if (m_inScene == 0) {
                SLootItemSaveData save;
                save.unknown8 = static_cast<blLevelObject*>(reward->pObject->GetLevelObject())->GetUID();
                save.expiryTime = BlSecondsSinceReferenceDate(0) + 3600.0;
                blVec2 pos = reward->pObject->blGameObject::GetPosition();
                save.unknown0 = pos.x;
                save.unknown4 = pos.y;
                save.collected = 0;
                blVec2 parent = reward->pObject->GetNode()->GetParentNode()->GetObject()->GetWorldPos(0);
                save.unknown4 = parent.y + reward->pObject->GetRealHeight() / 2.0f - 245.0f;
                if (location->unknown788 < 12) {
                    u32 index = location->unknown788++;
                    memcpy(&location->loot[index], &save, sizeof(save));
                }
            } else if (player->GetInventory()->CanAddItem(
                           static_cast<blLevelObject*>(reward->pObject->GetLevelObject()), 1, 1) == 0) {
                // the summary has no bound check (faithful)
                u32 j;
                for (j = 0; j < m_summaryCount; j++) {
                    if (m_summary[j].unknown0 == reward->id) {
                        j = 0xffffffff;
                        break;
                    }
                }
                if (j != 0xffffffff) {
                    m_summary[m_summaryCount].unknown0 = reward->id;
                    m_summary[m_summaryCount].unknown4 = reward->amount;
                    m_summaryCount++;
                }
            } else {
                blLevelObject* item = blSingleton<ObjectFactory>::Instance()->CreateLoot(reward->id, 0);
                if (item == nullptr)
                    continue;
                player->GetInventory()->AddItem(item, 1, 1);
                static_cast<blLevelObject*>(reward->pObject->GetLevelObject())->Recycle();
            }
        } else {
            player->Reward(static_cast<DPlayer::EPlayerReward_Type>(reward->type), reward->amount, reward->pObject);
        }
        if (reward->pShadow->GetLevelObject() != nullptr) {
            static_cast<blLevelObject*>(reward->pShadow->GetLevelObject())->Recycle();
        } else if (reward->pShadow != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(reward->pShadow);
            reward->pShadow = nullptr;
        }
        reward->pShadow = nullptr;
        m_pLoot->pRoot->GetNode()->AddChild(reward->pSmoke);
        // the object saved before the payout: paying can clear reward->pObject.
        reward->pSmoke->SetTransform(object->blGameObject::GetTransform());
        reward->pSmoke->RemoveEventCallback<LootManager>(300, this, &LootManager::OnRewardCollected);
        reward->pSmoke->GetBl2DInfo()->frame = 0;
        if (frames == 0.0f) {
            bl2DScene* scene = reward->pSmoke->GetBl2DInfo()->pScene;
            bl2DScene* scene2 = reward->pSmoke->GetBl2DInfo()->pScene;
            u32 index = Bl2DScene_GetAnimationIndexFromId(scene2, reward->pSmoke->GetBl2DInfo()->animation);
            frames = static_cast<f32>(Bl2DScene_GetAnimationFrameCountByIndex(scene, index));
        }
        reward->pSmoke->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), 0xffffffff, 0);
        reward->pSmoke->SetVisible(0);
        blSingleton<blTweener>::Instance()->RemoveTween(object);
        reward->pObject = nullptr;
    }
    if (m_pLoot->rewardCount != 0) {
        u32 delay = BlMin(static_cast<u32>(frames / 30.0f * 1000.0f), kZAMF_LocationFadeDurationMS - 50);
        blSingleton<blTimer>::Instance()->AddDelay<LootManager>(
            delay, this, &LootManager::OnCollectAllComplete, nullptr, 0);
    }
    m_bounceCount = 0;
    m_pBounceObject = nullptr;
}

// 001ef88c: the location's saved loot that has not expired (or is a fetch target) drops again at its marker.
void LootManager::LoadLoot()
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr)
        return;
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(
        scene, BlHash("bouncingicons_marker"), m_pLoot->pRoot);
    m_pLoot->pRoot->RemoveConstraint(scene->GetUniqueID());
    m_pLoot->pRoot->AddConstraint(scene->GetUniqueID(), 4);
    ZFQuests* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager();
    blSingleton<LocationManager>::Instance();
    SLocationSaveData* location = LocationManager::GetActiveLocationSaveData();
    for (u32 i = 0; i < location->unknown788; i++) {
        bool drop;
        if (location->loot[i].collected == 0 &&
            (location->loot[i].expiryTime > BlSecondsSinceReferenceDate(0) ||
                quests->IsFetchTarget(location->loot[i].unknown8) != 0))
            drop = true;
        else
            drop = false;
        if (drop) {
            location->loot[i].collected = 1;
            u32 item = location->loot[i].unknown8;
            SLootItemSaveData& loot = location->loot[i];
            blVec2 position = {loot.unknown0, loot.unknown4};
            AddLootToMarker(item, 0, position);
        }
    }
    location->unknown788 = 0;
}

// 001ef248: shadows follow their rewards, the queue spawns one entry per interval, and a bouncing object lands.
void LootManager::Update()
{
    bool skip;
    if (m_inScene == 0 &&
        (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() != 0 ||
            blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0))
        skip = true;
    else
        skip = false;
    if (skip)
        return;
    blSceneObject* container = m_pLoot->pContainer;
    if (container == nullptr) {
        if (m_inScene == 0)
            return;
        container = m_pLoot->pRoot->GetRegisteredParentAt(0);
    }
    if (container == nullptr)
        return;
    if (m_pLoot->pContainer == nullptr)
        return;
    u32 now = BlGetTimeInMs(1);
    blVec2 half;
    half.x = container->GetRealWidth() * 0.5f;
    half.y = BlAbs(container->GetRealHeight()) * 0.5f;
    for (u32 i = 0; i < m_pLoot->rewardCount; i++) {
        blSceneObject* object = m_pLoot->rewards[i].pObject;
        if (object == nullptr)
            continue;
        blSceneObject* shadow = m_pLoot->rewards[i].pShadow;
        blVec2 pos = object->GetWorldPos(1);
        pos.x = pos.x - half.x;
        pos.y = half.y - pos.y;
        shadow->SetPosition(pos);
    }
    bool ready;
    if (m_pLoot->queue.GetNumItems() != 0 && now > m_pLoot->nextSpawnTime &&
        now - m_pLoot->nextSpawnTime > s_lootSpawnInterval)
        ready = true;
    else
        ready = false;
    if (ready) {
        SLootData* data = m_pLoot->queue.Peek();
        bool sound;
        if (data->amount != 0 && blSingleton<zfCombatController>::Instance()->IsActive() == 0)
            sound = true;
        else
            sound = false;
        if (sound)
            blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ScavengePop.wav"), 0, 1);
        if (data->isReward != 0)
            SpawnReward(m_pLoot, static_cast<DPlayer::EPlayerReward_Type>(data->id), data->amount, data->x);
        else
            SpawnLootItem(m_pLoot, data->id, data->amount, data->unknown0C, data->x);
        m_pLoot->queue.Pop();
        m_pLoot->nextSpawnTime = now;
    }
    if (m_pBounceObject != nullptr && m_bounceCount > 1) {
        blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
        if (scene != nullptr) {
            blRect bounds = scene->GetSpriteBounds(BlHash("bouncingicons_marker"), kZAMF_SceneAtlas);
            f32 halfHeight = (bounds.max.y - bounds.min.y) / 2.0f;
            blVec2 pos = m_pBounceObject->blGameObject::GetPosition();
            if (BlFloatEqu(pos.y, m_pBounceObject->GetRealHeight() - halfHeight, 5.0f) != 0)
                OnBounceLand(m_pBounceObject);
        }
    }
}

// 001ef768: the saved rewards drop again at the player.
void LootManager::DropSavedLoot()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (m_save.count == 0)
        return;
    SLoot* loot = CreateLootContainer(player->GetSceneObject());
    for (u32 i = 0; i < m_save.count; i++) {
        if (m_save.rewards[i].type == 4) {
            u32 item = m_save.rewards[i].amount;
            AddLootItem(loot, item, 1, 0, 1, player->GetSceneObject()->GetWorldPos(1).x, 0);
        } else {
            DPlayer::EPlayerReward_Type type = static_cast<DPlayer::EPlayerReward_Type>(m_save.rewards[i].type);
            u32 amount = m_save.rewards[i].amount;
            AddReward(loot, type, amount, 0, player->GetSceneObject()->GetWorldPos(1).x, 0);
        }
    }
}

// 001f1428: items that did not fit drop at the player with an "Inventory full" halo.
void LootManager::SpawnSummaryLoot()
{
    if (m_summaryCount == 0 || m_summaryCount > 3) {
        m_summaryCount = 0;
        return;
    }
    m_inScene = 0;
    for (u32 i = 0; i < m_summaryCount; i++) {
        LootManager* manager = blSingleton<LootManager>::Instance();
        SLoot* loot = m_pLoot;
        u32 item = m_summary[i].unknown0;
        u32 count = m_summary[i].unknown4;
        blVec2 pos = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->GetWorldPos(0);
        manager->AddLootItem(loot, item, count, 1, 1, pos.x, 0);
    }
    if (m_summaryCount != 0) {
        blVec2 pos = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->GetWorldPos(0);
        blSingleton<blEffectManager>::Instance()->AddTextHalo(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Inventory full", 0x81), pos, 0xff000000);
        pos.x = pos.x - 2.0f;
        pos.y = pos.y + 2.0f;
        blSingleton<blEffectManager>::Instance()->AddTextHalo(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Inventory full", 0x81), pos, 0xff0000ff);
    }
    m_summaryCount = 0;
}

// 001f11d0
void LootManager::GenerateLootForFriend(DFriend* character)
{
    CharacterBase* base = character->As<CharacterBase>(nullptr);
    SLoot* loot = blSingleton<LootManager>::Instance()->CreateLootContainer(base->GetSceneObject());
    GenerateLootItemForFriend(character, loot);
}

// 001f1218: a friend drops one random item from its level's loot table.
void LootManager::GenerateLootItemForFriend(DFriend* character, SLoot* loot)
{
    u32 level = character->GetAttributeValue(ICharacter::kAttributeLevel);
    zamf::SFriendReward* reward = blSingleton<ZFMultiplayer>::Instance()->GetFriendRewardForLevel(level);
    zamf::SFriendLootEntry* entry = nullptr;
    if (reward == nullptr)
        return;
    s32 roll = BlRandom_NextUInt(0, 100);
    for (u32 i = 0; i < 4; i++) {
        entry = &reward->entries[i];
        roll -= reward->entries[i].chance;
        if (roll < 1) {
            entry = &reward->entries[i];
            break;
        }
    }
    if (entry == nullptr)
        return;
    u32 count = 0;
    char text[0x100];
    char* names[10];
    BlStrCpy(text, entry->items, 0x100);
    BlMemZero(names, sizeof(names));
    names[0] = text;
    char* split = BlStrGetFirstCharOccurrence(text, ';');
    while (split != nullptr) {
        count++;
        names[count] = split + 1;
        *split = 0;
        split = BlStrGetFirstCharOccurrence(names[count], ';');
    }
    u32 pick = BlRandom_NextUInt(0, count);
    u32 item = BlHash(names[pick]);
    blVec2 pos = character->As<CharacterBase>(nullptr)->GetSceneObject()->GetWorldPos(0);
    blSingleton<LootManager>::Instance()->AddLootItem(loot, item, entry->count, 1, 1, pos.x, 0);
}

// 001f0278: every reward is gone; the root leaves the scene and drops its children.
void LootManager::OnCollectAllComplete(blEvent* event)
{
    for (u32 i = 0; i < m_pLoot->rewardCount; i++) {
        if (m_pLoot->rewards[i].pSmoke != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pLoot->rewards[i].pSmoke);
            m_pLoot->rewards[i].pSmoke = nullptr;
        }
    }
    if (blSingleton<EpisodeManager>::Instance()->GetCurrentScene() != nullptr) {
        m_pLoot->pRoot->RemoveConstraint(
            blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->GetUniqueID());
    }
    m_pLoot->rewardCount = 0;
    blSceneObject* root = m_pLoot->pRoot;
    while (root->GetNode()->GetNumChildren() != 0)
        root->GetNode()->RemoveChild(root->GetNode()->GetFirstChild()->GetObject());
}

// 001f03dc: a touched reward is collected, or bounces away again while chat or the loot lock is on, or when it
// does not fit in the inventory (in the summary scene it goes to the summary loot).
void LootManager::OnTouchReward(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay<LootManager>(this, &LootManager::OnTouchReward, event->m_pUserData);
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blSceneObject* object = static_cast<blSceneObject*>(event->m_pUserData);
    if (object->GetLevelObject() != nullptr) {
        bool busy;
        if (blSingleton<zfChatController>::Instance()->IsActive(0) == 0 && m_save.locked == 0)
            busy = false;
        else
            busy = true;
        if (busy) {
            SLoot* loot = m_pLoot;
            SReward* reward = nullptr;
            for (u32 i = 0; i < loot->rewardCount; i++) {
                if (loot->rewards[i].pShadow == object) {
                    reward = &loot->rewards[i];
                    break;
                }
            }
            blSingleton<blTweener>::Instance()->RemoveTween(reward->pObject);
            blVec2 pos = reward->pObject->blGameObject::GetPosition();
            blSingleton<blTweener>::Instance()->AddTween(reward->pObject, 2000, blTweener::kTweenProgressLinear)
                ->TweenX(pos.x + BlRandom_NextFloat(-500.0f, 500.0f))
                ->RestrictInWorld();
            pos = reward->pObject->blGameObject::GetPosition();
            blSingleton<blTweener>::Instance()->AddTween(reward->pObject, 500, blTweener::kTweenProgressLinear)
                ->TweenY(pos.y + reward->pObject->GetRealHeight() / 2.0f + 122.5f)
                ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(3))
                ->WithCallback<LootManager>(this, &LootManager::OnReadyToBounce, nullptr);
            OnBounce(reward->pObject);
            return;
        }
        if (player->GetInventory()->CanAddItem(static_cast<blLevelObject*>(object->GetLevelObject()), 1, 0) == 0) {
            if (m_inScene == 0) {
                blVec2 pos = object->GetWorldPos(1);
                blSingleton<blEffectManager>::Instance()->AddTextHalo(
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Inventory full", 0x81), pos,
                    0xff000000);
                pos.x = pos.x - 2.0f;
                pos.y = pos.y + 2.0f;
                blSingleton<blEffectManager>::Instance()->AddTextHalo(
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Inventory full", 0x81), pos,
                    0xff0000ff);
            }
            SLoot* loot = m_pLoot;
            SReward* reward = nullptr;
            for (u32 i = 0; i < loot->rewardCount; i++) {
                if (loot->rewards[i].pShadow == object) {
                    reward = &loot->rewards[i];
                    break;
                }
            }
            blSingleton<EpisodeManager>::Instance()->CheckTutorialFlag(0x20);
            blSingleton<blTweener>::Instance()->RemoveTween(reward->pObject);
            if (m_inScene == 0) {
                blVec2 pos = reward->pObject->blGameObject::GetPosition();
                blSingleton<blTweener>::Instance()->AddTween(reward->pObject, 2000, blTweener::kTweenProgressLinear)
                    ->TweenX(pos.x + BlRandom_NextFloat(-500.0f, 500.0f))
                    ->RestrictInWorld();
                pos = reward->pObject->blGameObject::GetPosition();
                blSingleton<blTweener>::Instance()->AddTween(reward->pObject, 500, blTweener::kTweenProgressLinear)
                    ->TweenY(pos.y + reward->pObject->GetRealHeight() / 2.0f + 122.5f)
                    ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(3))
                    ->WithCallback<LootManager>(this, &LootManager::OnReadyToBounce, nullptr);
                OnBounce(reward->pObject);
                return;
            }
            // the summary has no bound check (faithful)
            u32 i;
            for (i = 0; i < m_summaryCount; i++) {
                if (m_summary[i].unknown0 == reward->id) {
                    i = 0xffffffff;
                    break;
                }
            }
            if (i != 0xffffffff) {
                m_summary[m_summaryCount].unknown0 = reward->id;
                m_summary[m_summaryCount].unknown4 = reward->amount;
                m_summaryCount++;
            }
            SetUpRewardForCollection(object, 1);
            return;
        }
    }
    if (object != nullptr)
        SetUpRewardForCollection(object, 0);
}

// 001ef12c: a reward added to the scene drops from the top of the bouncingicons_marker.
void LootManager::OnReadyToBounce(blEvent* event)
{
    blSceneObject* object = static_cast<blSceneObject*>(event->m_pSender);
    if (object->GetNode()->GetParentNode() == nullptr)
        return;
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr) {
        if (m_inScene != 0)
            scene = m_pLoot->pRoot->GetRegisteredParentAt(0);
        if (scene == nullptr)
            return;
    }
    blRect bounds = scene->GetSpriteBounds(BlHash("bouncingicons_marker"), kZAMF_SceneAtlas);
    f32 halfHeight = (bounds.max.y - bounds.min.y) / 2.0f;
    blSingleton<blTweener>::Instance()->AddTween(object, 0x5dc, blTweener::kTweenProgressLinear)
        ->TweenY(object->GetRealHeight() / 2.0f - halfHeight)
        ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(0))
        ->SetEffect(static_cast<blTweener::ETweenEffect_Type>(2));
}

// 001ef5b8
void LootManager::RemoveSavedLoot(DPlayer::EPlayerReward_Type type, u32 amount)
{
    for (u32 i = 0; i < m_save.count; i++) {
        if (m_save.rewards[i].type == static_cast<u32>(type) && m_save.rewards[i].amount == amount) {
            m_save.rewards.RemoveAt(i);
            m_save.count--;
            break;
        }
    }
    GetApp()->FlagDirty();
}

// 001ef650: locked loot on the ground fades and cannot be picked up.
void LootManager::SetLootLock(int locked)
{
    m_save.locked = locked;
    blLevelObject* object = nullptr;
    blObjectManager::LevelObjectPool* pool = blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Weapon);
    while (pool->IterationHasNext(object)) {
        object = pool->IterationNext(object);
        blSceneObject* scene = object->GetSceneObject();
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()->GetItemWithSceneObject(scene) !=
            nullptr)
            continue;
        if (locked == 0) {
            scene->SetTouchable(1);
            blSingleton<blTweener>::Instance()->AddTween(scene, 500, blTweener::kTweenProgressLinear)->TweenFade(0.0f);
        } else {
            scene->SetTouchable(0);
            blSingleton<blTweener>::Instance()->AddTween(scene, 0x15e, blTweener::kTweenProgressLinear)->TweenFade(0.5f);
        }
    }
}

// 001efa44
void LootManager::AddLootToMarker(u32 item, u32 unused, blVec2 position)
{
    blLevelObject* object = SpawnLootItem(m_pLoot, item, 1, 0, position.x);
    if (object != nullptr)
        object->GetSceneObject()->SetPosition(position);
}

// 001efab4: counts the bounces of one object and shows the count over it from the sixth on.
void LootManager::OnBounce(blSceneObject* object)
{
    char text[0x20];
    if (m_pBounceObject != object) {
        m_bounceCount = 0;
        m_pBounceObject = object;
    }
    m_bounceCount++;
    if (m_bounceCount <= 5)
        return;
    u32 colour = 0xffff0000;
    if (m_bounceCount > 100)
        colour = 0xff0000ff;
    else if (m_bounceCount > 50)
        colour = 0xff00ffff;
    else if (m_bounceCount > 20)
        colour = 0xff00ff00;
    BlStrPrintf(__FILE__, 0x2e3, text, sizeof(text), "%u", m_bounceCount);
    blVec2 position = object->GetFinalPosition();
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
    blVec2 front = { position.x - 2.0f, position.y + 2.0f };
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, front, colour);
}

// 001efbe4
void LootManager::OnBounceLand(blSceneObject* object)
{
    u32 count = m_bounceCount;
    if (blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("Bouncey")) < count)
        blSingleton<AchievementManager>::Instance()->SetFlag(BlHash("Bouncey"), m_bounceCount);
    if (m_pBounceObject == object) {
        m_bounceCount = 0;
        m_pBounceObject = nullptr;
    }
}

// 001f03ac
void LootManager::OnCleanUpFinalAnim(blEvent* event)
{
    if (event->m_pSender != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(event->m_pSender);
        event->m_pSender = nullptr;
    }
}

// 001eea64: the item and its shadow (a second copy, faded) go into the scene; a bouncing item is thrown from x.
blLevelObject* LootManager::SpawnLootItem(SLoot* loot, u32 item, u32 count, int bounce, f32 x)
{
    if (count == 0)
        return nullptr;
    SReward reward;
    reward.type = 4;
    reward.amount = count;
    reward.id = item;
    blLevelObject* object = blSingleton<ObjectFactory>::Instance()->CreateLoot(item, 0);
    if (object == nullptr) {
        RemoveSavedLoot(static_cast<DPlayer::EPlayerReward_Type>(4), item);
        return nullptr;
    }
    blSingleton<EpisodeManager>::Instance()->CheckTutorialArrow(object);
    blLevelObject* shadow = blSingleton<ObjectFactory>::Instance()->CreateLoot(item, 0);
    if (shadow == nullptr) {
        object->Recycle();
        return nullptr;
    }
    shadow->SetUID(BlHash("shadow"));
    reward.pObject = object->GetSceneObject();
    reward.pObject->AddEventCallback<LootManager>(1, this, &LootManager::OnObjectDestroyed, nullptr);
    reward.pShadow = shadow->GetSceneObject();
    reward.pSmoke = blSceneObject::CreateAsBl2D("smoke_anim.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    reward.pSmoke->SetTouchable(0);
    loot->rewards[loot->rewardCount++] = reward;
    loot->pRoot->GetNode()->AddChild(reward.pObject);
    reward.pObject->SetTouchable(0);
    reward.pShadow->AddEventCallback<LootManager>(0x64, this, &LootManager::OnTouchReward, reward.pShadow);
    reward.pShadow->SetAlpha(0.25f);
    reward.pObject->SetUniqueID(s_lootItem);
    reward.pShadow->SetUniqueID(s_lootItem);
    reward.pSmoke->SetUniqueID(s_lootItem);
    f32 offset = BlRandom_NextFloat(-1.0f, 1.0f) * 500.0f;
    reward.pObject->SetPosition(x, 0.0f);
    reward.pObject->FlipY();
    if (bounce != 0) {
        if (m_inScene == 0)
            blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 2000, blTweener::kTweenProgressLinear)
                ->TweenX(reward.pObject->blGameObject::GetPosition().x + offset)
                ->RestrictInWorld();
        else
            blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 2000, blTweener::kTweenProgressLinear)
                ->TweenX(reward.pObject->blGameObject::GetPosition().x + offset)
                ->RestrictInScene();
        blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 500, blTweener::kTweenProgressLinear)
            ->TweenY(reward.pObject->blGameObject::GetPosition().y + reward.pObject->GetRealHeight() / 2.0f + 245.0f)
            ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(3))
            ->WithCallback(this, &LootManager::OnReadyToBounce, nullptr);
        reward.pObject->SetScale(0.25f, 0.25f);
        blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 500, blTweener::kTweenProgressLinear)
            ->TweenScaleX(1.0f)
            ->TweenScaleY(1.0f);
        reward.pShadow->SetScale(0.25f, 0.25f);
        blSingleton<blTweener>::Instance()->AddTween(reward.pShadow, 500, blTweener::kTweenProgressLinear)
            ->TweenScaleX(1.0f)
            ->TweenScaleY(1.0f);
    }
    reward.pShadow->SetTransform(reward.pObject->blGameObject::GetTransform());
    reward.pShadow->FlipY();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr && m_inScene != 0)
        scene = m_pLoot->pRoot->GetRegisteredParentAt(0);
    if (scene == nullptr) {
        static_cast<blLevelObject*>(reward.pObject->GetLevelObject())->Recycle();
        static_cast<blLevelObject*>(reward.pShadow->GetLevelObject())->Recycle();
        if (reward.pSmoke != nullptr)
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(reward.pSmoke);
        return nullptr;
    }
    // the shadow lies in the scene under the item, in scene coordinates
    scene->GetNode()->AddChild(reward.pShadow);
    blVec2 position = reward.pObject->GetWorldPos(1);
    position.x = position.x - scene->GetRealWidth() / 2.0f;
    position.y = scene->GetRealHeight() / 2.0f - position.y;
    reward.pShadow->SetPosition(position);
    if (m_save.locked != 0) {
        reward.pObject->SetTouchable(0);
        blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 0x15e, blTweener::kTweenProgressLinear)
            ->TweenFade(0.5f);
    }
    u32 metatype = object->GetMetatype();
    bool quest = L_IsQuestItem(object);
    bool bonus = L_HasBonus(object);
    bool bonus4 = L_HasBonusValue4(object);
    if (L_IsCandy(object))
        AddHalloweenLootEffect(object->GetSceneObject());
    else if (quest)
        AddQuestLootEffect(object->GetSceneObject());
    else if (metatype == kMetatype_Equipment || metatype == kMetatype_Weapon)
        AddEquipmentLootEffect(object->GetSceneObject());
    else if (bonus)
        AddHealthLootEffect(object->GetSceneObject());
    else if (bonus4)
        AddEnergyLootEffect(object->GetSceneObject());
    return static_cast<blLevelObject*>(reward.pObject->GetLevelObject());
}

// 001f105c: the collected reward's object (the listener's user data) is deleted; the last one empties the root.
void LootManager::OnRewardCollected(blEvent* event)
{
    if (event == nullptr)
        return;
    blGameObject* object = static_cast<blGameObject*>(event->m_pUserData);
    if (object == nullptr)
        return;
    SReward* reward = nullptr;
    u32 i;
    for (i = 0; i < m_pLoot->rewardCount; i++) {
        if (m_pLoot->rewards[i].pSmoke == object) {
            reward = &m_pLoot->rewards[i];
            break;
        }
    }
    if (reward == nullptr)
        return;
    event->m_pSender->RemoveEventCallback<LootManager>(300, this, &LootManager::OnRewardCollected);
    if (object != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(object);
        object = nullptr;
    }
    m_pLoot->rewards.RemoveAt(i);
    m_pLoot->rewardCount--;
    if (m_pLoot->rewardCount == 0) {
        blSceneObject* root = m_pLoot->pRoot;
        while (root->GetNode()->GetNumChildren() != 0)
            root->GetNode()->RemoveChild(root->GetNode()->GetFirstChild()->GetObject());
    }
}

// 001f095c: a touched reward shows its halo text, plays its pickup sound, puffs smoke and is paid out (unless
// `summary`: the item went to the summary loot). a collected item leaves the location's saved loot.
void LootManager::SetUpRewardForCollection(blSceneObject* object, int summary)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blLevelObject* item = static_cast<blLevelObject*>(object->GetLevelObject());
    object->RemoveEventCallback<LootManager>(100, this, &LootManager::OnTouchReward);
    SLoot* loot = m_pLoot;
    SReward* reward = nullptr;
    for (u32 i = 0; i < loot->rewardCount; i++) {
        if (loot->rewards[i].pShadow == object) {
            reward = &loot->rewards[i];
            break;
        }
    }
    if (reward == nullptr || reward->pObject == nullptr || reward->pShadow == nullptr)
        return;
    reward->pObject->RemoveAllRegisteredParents();
    reward->pObject->SetVisible(0);
    reward->pShadow->SetVisible(0);
    if (reward->pObject == m_pBounceObject) {
        m_pBounceObject = nullptr;
        m_bounceCount = 0;
    }
    u32 sound = 0;
    u32 colour = BlColour_FromHexString("2da7ed");
    char text[0x80];
    if (reward->type == DPlayer::kPlayerRewardItem) {
        reward->pObject->FlipY();
        if (L_IsQuestItem(item)) {
            colour = BlColour_FromHexString("fff600");
        } else if (L_HasBonus(item)) {
            colour = BlColour_FromHexString("ff4c9e");
        } else {
            bool gear;
            if (item->GetMetatype() == kMetatype_Equipment || item->GetMetatype() == kMetatype_Weapon)
                gear = true;
            else
                gear = false;
            if (gear)
                colour = BlColour_FromHexString("4ae1f3");
            else
                colour = 0xffffffff;
        }
        const char* name = blSingleton<blStringManager>::Instance()->GetLocalizedString(L_GetItemTypeName(item), 0x80);
        BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%s", name);
        if (blSingleton<LocationManager>::Instance()->GetLootMetatype(reward->id) == kMetatype_Weapon)
            sound = BlHash("ZAMF_WeaponLootPickup.wav");
        else if (reward->id == BlHash("large health"))
            sound = BlHash("ZAMF_MedKitPickup.wav");
        else if (L_IsStackable(item))
            sound = BlHash("ZAMF_AmmoPickup.wav");
    } else {
        switch (reward->type) {
        case DPlayer::kPlayerRewardEnergy:
            colour = BlColour_FromHexString("2da7ed");
            sound = BlHash("ZAMF_XpPickup.wav");
            break;
        case DPlayer::kPlayerRewardCash:
            colour = BlColour_FromHexString("00d760");
            sound = BlHash("ZAMF_CashPickUp.wav");
            break;
        case DPlayer::kPlayerRewardGold:
            colour = BlColour_FromHexString("ffc600");
            sound = BlHash("ZAMF_CashPickUp.wav");
            break;
        case DPlayer::kPlayerRewardXP:
            colour = BlColour_FromHexString("d519d8");
            sound = BlHash("ZAMF_XpPickup.wav");
            break;
        case DPlayer::kPlayerRewardEvent:
            colour = blSingleton<ZFEventManager>::Instance()->GetActiveEventData()->colour;
            sound = BlHash("ZAMF_XpPickup.wav");
            break;
        case DPlayer::kPlayerRewardHealth:
            colour = BlColour_FromHexString("ff0064");
            sound = BlHash("ZAMF_XpPickup.wav");
            break;
        default:
            break;
        }
        BlStrPrintf(__FILE__, __LINE__, text, 0x80, "+%u", reward->amount);
    }
    blVec2 shadowOffset = {3.0f, -3.0f};
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, reward->pObject->GetPosition() + shadowOffset, 0xff000000);
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, reward->pObject->GetPosition(), colour);
    if (sound != 0)
        blSingleton<blSoundManager>::Instance()->Play(sound, 0, 1);
    loot->pRoot->GetNode()->AddChild(reward->pSmoke);
    reward->pSmoke->SetTransform(reward->pObject->blGameObject::GetTransform());
    reward->pSmoke->GetBl2DInfo()->frame = 0;
    reward->pSmoke->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), 0xffffffff, 0);
    reward->pSmoke->RemoveEventCallback<LootManager>(300, this, &LootManager::OnRewardCollected);
    reward->pSmoke->AddEventCallback<LootManager>(300, this, &LootManager::OnRewardCollected, reward->pSmoke);
    if (reward->type == DPlayer::kPlayerRewardItem && m_inScene == 0) {
        blSingleton<LocationManager>::Instance();
        SLocationSaveData* location = LocationManager::GetActiveLocationSaveData();
        for (u32 i = 0; i < location->unknown788; i++) {
            if (location->loot[i].unknown8 == static_cast<blLevelObject*>(reward->pObject->GetLevelObject())->GetUID()) {
                location->loot.RemoveAt(i);
                location->unknown788--;
                break;
            }
        }
    }
    if (summary == 0)
        player->Reward(static_cast<DPlayer::EPlayerReward_Type>(reward->type), reward->amount, reward->pObject);
    if (reward->type == DPlayer::kPlayerRewardItem)
        RemoveSavedLoot(static_cast<DPlayer::EPlayerReward_Type>(reward->type), reward->id);
    else
        RemoveSavedLoot(static_cast<DPlayer::EPlayerReward_Type>(reward->type), reward->amount);
    if (reward->pShadow->GetLevelObject() != nullptr) {
        static_cast<blLevelObject*>(reward->pShadow->GetLevelObject())->Recycle();
    } else if (reward->pShadow != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(reward->pShadow);
        reward->pShadow = nullptr;
    }
    reward->pObject = nullptr;
    reward->pShadow = nullptr;
}

// 001ee0cc: a reward icon (and its shadow, which takes the touches) bounces out of the container. untouched, it
// is collected after 15 s.
void LootManager::SpawnReward(SLoot* loot, DPlayer::EPlayerReward_Type type, u32 amount, f32 x)
{
    if (amount == 0)
        return;
    SReward reward;
    BlMemZero(&reward, sizeof(reward));
    reward.amount = amount;
    reward.type = type;
    u32 sprite = 0;
    switch (type) {
    case DPlayer::kPlayerRewardCash:
        if (amount <= 4)
            sprite = BlHash("cash_icon_single");
        else if (amount <= 24)
            sprite = BlHash("cash_icon_large");
        else
            sprite = BlHash("cash_icon_xlarge");
        break;
    case DPlayer::kPlayerRewardXP:
        if (amount <= 4)
            sprite = BlHash("xp_icon_single");
        else if (amount <= 24)
            sprite = BlHash("exp_icon_large");
        else
            sprite = BlHash("exp_icon_xlarge");
        break;
    case DPlayer::kPlayerRewardGold:
        sprite = BlHash("gold_icon_large");
        break;
    case DPlayer::kPlayerRewardEnergy:
        sprite = BlHash("energy_icon_large");
        break;
    case DPlayer::kPlayerRewardEvent: {
        ZFEventManager::SEvent* event = blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
        if (event == nullptr)
            return;
        // the currency's three sprites are consecutive ids
        if (amount > 24)
            sprite = event->currency.sprite + 2;
        else if (amount > 4)
            sprite = event->currency.sprite + 1;
        else
            sprite = event->currency.sprite;
        break;
    }
    case DPlayer::kPlayerRewardHealth:
        sprite = BlHash("health_heart");
        break;
    default:
        return;
    }
    reward.pObject = blSceneObject::CreateAsSprite(sprite, kZAMF_UIMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
    reward.pShadow = blSceneObject::CreateAsSprite(sprite, kZAMF_UIMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
    reward.pObject->AddEventCallback<LootManager>(1, this, &LootManager::OnObjectDestroyed, nullptr);
    switch (type) {
    case DPlayer::kPlayerRewardHealth:
        AddHealthLootEffect(reward.pObject);
        break;
    case DPlayer::kPlayerRewardEnergy:
        AddEnergyLootEffect(reward.pObject);
        break;
    case DPlayer::kPlayerRewardGold:
        AddGoldLootEffect(reward.pObject);
        break;
    case DPlayer::kPlayerRewardEvent:
        L_AddEventCurrencyEffect(reward.pObject, blSingleton<ZFEventManager>::Instance()->GetActiveEventData()->colour);
        break;
    default:
        break;
    }
    reward.pSmoke = blSceneObject::CreateAsBl2D("smoke_anim.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    reward.pSmoke->SetTouchable(0);
    loot->rewards[loot->rewardCount++] = reward;
    loot->pRoot->GetNode()->AddChild(reward.pObject);
    reward.pObject->SetTouchable(0);
    reward.pShadow->AddEventCallback<LootManager>(0x64, this, &LootManager::OnTouchReward, reward.pShadow);
    blSingleton<blTimer>::Instance()->AddDelay<LootManager>(15000, this, &LootManager::OnTouchReward, reward.pShadow, 0);
    reward.pShadow->AddEventCallback<LootManager>(1, this, &LootManager::OnShadowDestroyed, nullptr);
    reward.pShadow->SetAlpha(0.25f);
    reward.pObject->SetUniqueID(s_lootItem);
    reward.pShadow->SetUniqueID(s_lootItem);
    reward.pSmoke->SetUniqueID(s_lootItem);
    f32 offset = BlRandom_NextFloat(-1.0f, 1.0f) * 500.0f;
    reward.pObject->SetPosition(x, 0.0f);
    if (m_inScene == 0)
        blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 2000, blTweener::kTweenProgressLinear)
            ->TweenX(reward.pObject->blGameObject::GetPosition().x + offset)
            ->RestrictInWorld();
    else
        blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 2000, blTweener::kTweenProgressLinear)
            ->TweenX(reward.pObject->blGameObject::GetPosition().x + offset)
            ->RestrictInScene();
    blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 500, blTweener::kTweenProgressLinear)
        ->TweenY(reward.pObject->blGameObject::GetPosition().y + reward.pObject->GetRealHeight() / 2.0f + 245.0f)
        ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(3))
        ->WithCallback(this, &LootManager::OnReadyToBounce, nullptr);
    reward.pShadow->SetTransform(reward.pObject->blGameObject::GetTransform());
    reward.pShadow->FlipY();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr && m_inScene != 0)
        scene = m_pLoot->pRoot->GetRegisteredParentAt(0);
    if (scene == nullptr) {
        // the entry stays in the rewards (faithful)
        if (reward.pObject != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(reward.pObject);
            reward.pObject = nullptr;
        }
        if (reward.pShadow != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(reward.pShadow);
            reward.pShadow = nullptr;
        }
        if (reward.pSmoke != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(reward.pSmoke);
            reward.pSmoke = nullptr;
        }
        return;
    }
    scene->GetNode()->AddChild(reward.pShadow);
    blVec2 position = reward.pObject->GetWorldPos(1);
    position.x = position.x - scene->GetRealWidth() / 2.0f;
    position.y = scene->GetRealHeight() / 2.0f - position.y;
    reward.pShadow->SetPosition(position);
    reward.pObject->SetScale(0.25f, 0.25f);
    blSingleton<blTweener>::Instance()->AddTween(reward.pObject, 500, blTweener::kTweenProgressLinear)
        ->TweenScaleX(1.0f)
        ->TweenScaleY(1.0f);
    reward.pShadow->SetScale(0.25f, 0.25f);
    blSingleton<blTweener>::Instance()->AddTween(reward.pShadow, 500, blTweener::kTweenProgressLinear)
        ->TweenScaleX(1.0f)
        ->TweenScaleY(1.0f);
}
