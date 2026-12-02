#include "decorator_enemy.h"
#include "Decomp.h"
#include "character_base.h"
#include "decorator_player.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "global.h"
#include "loot_manager.h"
#include "location_manager.h"
#include "object_factory.h"
#include "tutorial_arrow_component.h"
#include "zamf_utilities.h"
#include "zf_combatcontroller.h"
#include "zf_eventmanager.h"
#include "zf_rarespawns.h"
#include "bl_2dscene.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"

// 0040e334..0040e33c: static init 001739f8 (_INIT_22 00173e78), after zamf_utilities.h's statics.
static u32 s_walkStart = BlHash("walk_start");
static u32 s_runCycle = BlHash("run_cycle");
static u32 s_walkEnd = BlHash("walk_end");

// 0040e290
u32 DEnemy::s_numDefinitions;
// 0040e294
DEnemy::SEnemyDefinition* DEnemy::s_pDefinitions;

// 0016d5d4
void DEnemy::SetName(const char* name)
{
    As<CharacterBase>(nullptr)->SetName(name);
}

// 0016d5f8
DEnemy::SEnemyDefinition* DEnemy::GetEnemyDefinition()
{
    return &m_definition;
}

// 0016d608
blSceneObject* DEnemy::GetSceneObject()
{
    return As<CharacterBase>(nullptr)->GetSceneObject();
}

// 0016fd84
DEnemy::DEnemy(ICharacter* decorated)
    : CharacterWrapper(decorated)
{
    m_staggered = 0;
    m_shielded = 0;
}

// 0016fdcc (0016fe90 deleting)
DEnemy::~DEnemy()
{
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    player->RemoveEventCallback(0x12e, this, &DEnemy::TakeHitComplete);
    blSceneObject* scene = GetSceneObject();
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, (u32)-1);
}

// 0016feb0
void DEnemy::Reset()
{
    CharacterWrapper::Reset();
    CharacterBase* base = As<CharacterBase>(nullptr);
    u32 enemy = base->GetSpawnData()->enemy;
    if (enemy != 0)
        LinkToDef(enemy);
    blGuardedArray<int, 16>& attributes = m_definition.attributes;
    if (attributes[4] == -1) {
        // a levelless enemy takes the player's level, plus 2 minus 0..4.
        attributes[4] = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(kAttributeLevel);
        attributes[4] += 2;
        attributes[4] -= BlRandom_NextUInt(0, 4);
        attributes[4] = BlClamp(attributes[4], 1, 30);
        if (blSingleton<EpisodeManager>::Instance()->GetVariable(BlHash("theme_active")) != 0) {
            u32 resisted;
            u32 weak;
            blSingleton<EpisodeManager>::Instance()->GetMissionTheme(&resisted, &weak);
            f32 weakMultiplier = BlRandom_NextFloat(1.1f, 1.6f);
            f32 resistMultiplier = BlRandom_NextFloat(0.5f, 0.9f);
            m_definition.weaknesses[0].type = weak;
            m_definition.weaknesses[0].multiplier = weakMultiplier;
            m_definition.weaknesses[1].type = resisted;
            m_definition.weaknesses[1].multiplier = resistMultiplier;
        }
    }
    zamf::SEnemyGenerationProperties properties =
        blSingleton<ObjectFactory>::Instance()->GetEnemyPropertiesForLevel(attributes[4]);
    for (u32 i = m_definition.numAttacks; i < 5; i++)
        BlMemZero(&m_definition.attacks[i], 0x14);
    SetName(blSingleton<blStringManager>::Instance()->GetLocalizedString(m_definition.name, 0x81));
    SetAttribute(kAttributeLevel, attributes[4]);
    m_unknown19C[0] = properties.unknown10[0] + (f32)attributes[2];
    m_unknown19C[1] = properties.unknown10[1] + (f32)attributes[2];
    m_unknown19C[2] = properties.unknown10[2] + (f32)attributes[2];
    m_staggered = 0;
    if (m_definition.bossRegen == 0) {
        m_definition.cashMin += properties.cashMin;
        m_definition.cashMax += properties.cashMax;
        m_definition.xpMin += properties.xpMin;
        m_definition.xpMax += properties.xpMax;
        m_definition.eventMin = properties.eventMin;
        m_definition.eventMax = properties.eventMax;
        BlMemCpy(m_definition.hitRewards, properties.hitRewards, 0x40);
        // the level's pools fill the empty ones.
        u32 used = 0;
        for (u32 i = 0; i < 6 && used < 3; i++) {
            if ((f64)(m_definition.pools[i].chance == 0.0f) > 0.00001) {
                memcpy(&m_definition.pools[i], &properties.pools[used], sizeof(zamf::SLootPool));
                used++;
            }
        }
    } else {
        m_definition.cashMin += properties.bossCashMin;
        m_definition.cashMax += properties.bossCashMax;
        m_definition.xpMin += properties.bossXpMin;
        m_definition.xpMax += properties.bossXpMax;
        m_definition.eventMin = properties.bossEventMin;
        m_definition.eventMax = properties.bossEventMax;
        BlMemCpy(m_definition.hitRewards, properties.bossHitRewards, 0x40);
        u32 used = 0;
        for (u32 i = 0; i < 6 && used < 3; i++) {
            if ((f64)(m_definition.pools[i].chance == 0.0f) > 0.00001) {
                memcpy(&m_definition.pools[i], &properties.bossPools[used], sizeof(zamf::SLootPool));
                used++;
            }
        }
    }
    if (base->GetSpawnData()->unknown20 != 0) {
        SetAttribute((ECharacterAttribute_Type)2, attributes[2]);
        SetAttribute((ECharacterAttribute_Type)3, attributes[3]);
        SetAttribute(kAttributeMaxHealth, attributes[0]);
        SetAttribute(kAttributeMaxEnergy, attributes[7]);
        SetAttribute((ECharacterAttribute_Type)10, attributes[10]);
        SetAttribute((ECharacterAttribute_Type)9, attributes[9]);
        SetAttribute(kAttributeHealth, attributes[0]);
        SetAttribute(kAttributeEnergy, attributes[7]);
        u32 bonus = 1;
        if (m_definition.bossRegen == 0)
            bonus = BlRandom_NextUInt(properties.healthBonusMin, properties.healthBonusMax);
        else
            bonus = properties.bossHealthBonus;
        SetAttribute(kAttributeMaxHealth, attributes[0] + bonus);
        SetAttribute(kAttributeHealth, attributes[0] + bonus);
    }
}

// 00170740
DEnemy::SEnemyDefinition* DEnemy::GetEnemyDefinition(u32 enemy)
{
    SEnemyDefinition* found = nullptr;
    for (u32 i = 0; i < s_numDefinitions && found == nullptr; i++) {
        if (s_pDefinitions[i].id == enemy)
            found = &s_pDefinitions[i];
    }
    return found;
}

// 001707b4
void DEnemy::Init()
{
    CharacterWrapper::Init();
    SetName(blSingleton<blStringManager>::Instance()->GetLocalizedString("Zombie", 0x81));
    blSceneObject* scene = GetSceneObject();
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, (u32)-1);
    blSingleton<blEffectManager>::Instance()->MakeButtonColoured(scene, (u32)-1, (u32)-1, this, &DEnemy::OnTouchEnemy,
        (u32)(uintptr_t)this, nullptr, 0);
    m_staggered = 0;
    m_shielded = 0;
}

// 0017087c
void DEnemy::PrepareAttack(ICharacter* target)
{
    bool walk = false;
    bool ranged = false;
    CharacterBase* targetBase = target->As<CharacterBase>(nullptr);
    CharacterBase* base = As<CharacterBase>(nullptr);
    int range = base->CheckRange(targetBase->GetSceneObject(), 1);
    int direction = 0;
    if (range > 0)
        direction = 1;
    else if (range < 0)
        direction = -1;
    SEnemyDefinition* definition = GetEnemyDefinition();
    for (u32 i = 0; i < definition->numAttacks; i++) {
        if (definition->attacks[i].ranged != 0)
            ranged = true;
    }
    // out of reach: walk up, unless a ranged enemy shoots from here (80%).
    if (direction != 0) {
        walk = true;
        if (ranged && BlRandom_NextUInt(0, 99) < 80)
            walk = false;
    }
    if (walk) {
        blSceneObject* scene = GetSceneObject();
        if ((direction == 1 && !scene->IsFlippedX()) || (direction == -1 && scene->IsFlippedX()))
            scene->FlipX();
        scene->ClearAnimationQueue();
        scene->QueueAnimation(s_walkStart, (f32)(direction * 122), 1, blSceneObject::kBl2DAnimState0, (u32)-1);
        scene->QueueAnimation(s_walkEnd, (f32)(direction * 122), 1, blSceneObject::kBl2DAnimState0, (u32)-1);
        scene->AddEventCallback(0x12e, blSingleton<zfCombatController>::Instance(),
            &zfCombatController::OnZombieAttackEnd, nullptr);
        m_attackAnimation = s_walkEnd;
        if (BlAbs(range) > 2)
            blSingleton<zfCombatController>::Instance()->HideBubble();
    } else {
        AsHead()->Attack(target);
    }
}

// 00170a98
void DEnemy::Attack(ICharacter* target)
{
    CharacterWrapper::Attack(target);
}

// 00170ab0: past the attack's last frame, or a quarter of the way in.
bool DEnemy::ShouldStartQTE()
{
    blSceneObject* scene = GetSceneObject();
    bl2DScene* bl2d = scene->GetBl2DInfo()->pScene;
    u32 frames = Bl2DScene_GetAnimationFrameCountByIndex(bl2d, Bl2DScene_GetAnimationIndexFromId(bl2d, m_attackAnimation));
    if (scene->GetBl2DInfo()->frame < frames - 1 && !((f32)scene->GetBl2DInfo()->frame > (f32)frames * 0.25f))
        return false;
    return true;
}

// 00170b6c: the user data is the effect's owner.
void DEnemy::OnEffectAnimationEnd(blEvent* event)
{
    blSceneObject* scene = (blSceneObject*)event->m_pUserData;
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("efx"), nullptr);
    scene->RemoveEventCallback(0x12c, this, &DEnemy::OnEffectAnimationEnd);
}

// 00170bd8
void DEnemy::React(u32 type, int value, u32 data)
{
    CharacterWrapper::React(type, value, data);
    m_shielded = 0;
    blSceneObject* scene = GetSceneObject();
    scene->ClearAnimationQueue();
    if (scene->HasAnim(type) == 0)
        scene->QueueAnimation(BlHash("melee01_1"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    else
        scene->QueueAnimation(type, 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    EnemyHud* hud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    blSceneObject* effect = hud->GetEffect(data);
    if (effect != nullptr) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("efx"), effect);
        if (effect->HasAnim(type) != 0)
            effect->SetAnimState(blSceneObject::kBl2DAnimState0, type, 1);
    }
    scene->HideBl2DSprite(BlHash("handgun"));
    scene->HideBl2DSprite(BlHash("crossbow"));
    scene->HideBl2DSprite(BlHash("shotgun"));
    scene->HideBl2DSprite(BlHash("machine"));
    scene->HideBl2DSprite(BlHash("flamethrower"));
    scene->HideBl2DSprite(BlHash("chainsaw"));
    scene->HideBl2DSprite(BlHash("grenade"));
    if (BlHash("crossbow_1") == type)
        scene->ShowBl2DSprite(BlHash("crossbow"), 0);
    else if (BlHash("handgun_1") == type)
        scene->ShowBl2DSprite(BlHash("handgun"), 0);
    else if (BlHash("shotgun_1") == type)
        scene->ShowBl2DSprite(BlHash("shotgun"), 0);
    else if (BlHash("machine_1") == type)
        scene->ShowBl2DSprite(BlHash("machine"), 0);
    else if (BlHash("electric_1") == type)
        scene->ShowBl2DSprite(BlHash("electric"), 0);
    else if (BlHash("grenade_1") == type)
        scene->ShowBl2DSprite(BlHash("grenade"), 0);
    else if (BlHash("shotgunexplosive_1") == type)
        scene->ShowBl2DSprite(BlHash("grenade"), 0);
    else if (BlHash("flamethrower_1") == type)
        scene->ShowBl2DSprite(BlHash("flamethrower"), 0);
    else if (BlHash("chainsaw_1") == type)
        scene->ShowBl2DSprite(BlHash("chainsaw"), 0);
    if (effect != nullptr) {
        if (value == 0)
            scene->HideBl2DSprite(BlHash("critical"));
        else
            scene->ShowBl2DSprite(BlHash("critical"), 0);
    }
}

// 00171028
void DEnemy::TakeHit(u32 attack, u32 damage, int critical, f32 scale)
{
    blSceneObject* scene = GetSceneObject();
    SSpawnSaveData* spawn = As<CharacterBase>(nullptr)->GetSpawnData();
    if (spawn->unknown14 == 0) {
        blSingleton<zfCombatController>::Instance()->RequestShutdown();
        return;
    }
    spawn->regenTime = (u32)BlSecondsSinceReferenceDate(0);
    // here attack is the hit's damage and damage its element.
    for (u32 i = 0; i < 5 && damage != 0; i++) {
        SWeakness* weakness = &GetEnemyDefinition()->weaknesses[i];
        if (weakness->type == damage) {
            attack = (u32)((f32)attack * weakness->multiplier);
            // a position for a text is worked out, then not used.
            blVec2 position;
            if (scene->IsSubRendered(0)) {
                position = scene->GetPosition();
                position.x = position.x - scene->GetWidth() / 2.0f;
                position.y = position.y - scene->GetHeight() / 4.0f;
            } else {
                position = scene->GetFinalPosition();
                position.y = position.y + scene->GetHeight();
            }
            (void)position;
            scale = weakness->multiplier;
            break;
        }
    }
    if (m_shielded != 0) {
        scene->ClearAnimationQueue();
        blVec2 position;
        if (scene->IsSubRendered(0)) {
            position = scene->GetPosition();
            position.x = position.x - scene->GetWidth() / 2.0f;
            position.y = position.y - scene->GetHeight() / 4.0f;
        } else {
            position = scene->GetFinalPosition();
            position.y = position.y + scene->GetHeight();
        }
        char text[0x20];
        BlStrPrintf(__FILE__, __LINE__, text, 0x20,
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Miss!", 0x81));
        position.y = position.y + 70.0f;
        position.x = position.x + 100.0f;
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
        position.x = position.x - 2.0f;
        position.y = position.y + 2.0f;
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, BlColour_FromHexString("A9A9A9"));
        return;
    }
    CharacterWrapper::TakeHit(attack, damage, critical, scale);
    ModifyAttribute(kAttributeHealth, -(int)attack, 0);
    if (blSingleton<zfCombatController>::Instance()->IsActive()) {
        EnemyHud* hud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
        hud->OnDamage();
    }
    if (GetAttributeValue(kAttributeHealth) <= 0) {
        blSingleton<blEffectManager>::Instance()->RemoveButton(GetSceneObject(), (u32)-1);
        AsHead()->Die();
        blSingleton<zfCombatController>::Instance()->RequestShutdown();
        blSingleton<EpisodeManager>::Instance()->SetEnemyDying(1);
        blLevelObject* object = (blLevelObject*)scene->GetLevelObject();
        if (object != nullptr && object->HasComponent(kTutorialArrowComponent_Name) != 0) {
            TutorialArrowComponent* arrow = (TutorialArrowComponent*)object->GetComponent(kTutorialArrowComponent_Name);
            arrow->SetVisible(0);
        }
        return;
    }
    if (blSingleton<zfCombatController>::Instance()->IsActive()) {
        LootManager::SLoot* loot = blSingleton<LootManager>::Instance()->CreateLootContainer(GetSceneObject());
        for (u32 i = 0; i < 5; i++) {
            SHitReward* reward = &m_definition.hitRewards[i];
            if (reward->type == 0 || reward->type == (u32)BlHash(""))
                continue;
            f32 roll = BlRandom_NextFloat(0.0f, 1.0f);
            if (!(reward->chance > roll))
                continue;
            u32 amount = BlRandom_NextUInt(reward->min, reward->max);
            LootManager* manager;
            if (reward->type == (u32)BlHash("exp")) {
                manager = blSingleton<LootManager>::Instance();
                manager->AddReward(loot, DPlayer::kPlayerRewardXP, amount, 1, GetSceneObject()->GetWorldPos(1).x, 0);
            } else if (reward->type == (u32)BlHash("energy")) {
                manager = blSingleton<LootManager>::Instance();
                manager->AddReward(loot, DPlayer::kPlayerRewardEnergy, amount, 1, GetSceneObject()->GetWorldPos(1).x, 0);
            } else if (reward->type == (u32)BlHash("cash")) {
                manager = blSingleton<LootManager>::Instance();
                manager->AddReward(loot, DPlayer::kPlayerRewardCash, amount, 1, GetSceneObject()->GetWorldPos(1).x, 0);
            } else if (reward->type == (u32)BlHash("health")) {
                manager = blSingleton<LootManager>::Instance();
                manager->AddReward(loot, DPlayer::kPlayerRewardHealth, amount, 1, GetSceneObject()->GetWorldPos(1).x, 0);
            } else if (reward->type == (u32)BlHash("event")) {
                manager = blSingleton<LootManager>::Instance();
                manager->AddReward(loot, DPlayer::kPlayerRewardEvent, amount, 1, GetSceneObject()->GetWorldPos(1).x, 0);
            } else if (reward->type == (u32)BlHash("gold")) {
                manager = blSingleton<LootManager>::Instance();
                manager->AddReward(loot, DPlayer::kPlayerRewardGold, amount, 1, GetSceneObject()->GetWorldPos(1).x, 0);
            } else {
                manager = blSingleton<LootManager>::Instance();
                u32 item = reward->type;
                manager->AddLootItem(loot, item, amount, 1, 1, GetSceneObject()->GetWorldPos(1).x, 0);
            }
        }
        GetApp()->FlagDirty();
    }
}

// 00171848
void DEnemy::TakeHitComplete(blEvent* event) {}

// 00171854
int DEnemy::ShouldRetalliate()
{
    int health = GetAttributeValue(kAttributeHealth);
    if (health <= 0)
        return 0;
    if (m_staggered != 0) {
        m_staggered = 0;
        return 0;
    }
    return m_definition.retaliateChance > BlRandom_NextFloat(0.0f, 1.0f) ? 1 : 0;
}

// 001718dc
void DEnemy::SpawnLoot()
{
    blSceneObject* scene = GetSceneObject();
    if (scene->GetLevelObject() == nullptr)
        return;
    LootManager::SLoot* loot = blSingleton<LootManager>::Instance()->CreateLootContainer(scene);
    blVec2 position = scene->GetWorldPos(1);
    ZFEventCurrencyEvent event(6000, GetSceneObject(), loot, position.x, 0);
    event.source = m_definition.id;
    blSingleton<ZFEventManager>::Instance()->RaiseEvent(&event);
    if (m_definition.xpChance > BlRandom_NextFloat(0.0f, 1.0f))
        blSingleton<LootManager>::Instance()->AddReward(loot, DPlayer::kPlayerRewardXP,
            BlRandom_NextInt(m_definition.xpMin, m_definition.xpMax), 1, position.x, 700);
    if (m_definition.cashChance > BlRandom_NextFloat(0.0f, 1.0f))
        blSingleton<LootManager>::Instance()->AddReward(loot, DPlayer::kPlayerRewardCash,
            BlRandom_NextInt(m_definition.cashMin, m_definition.cashMax), 1, position.x, 700);
    if (m_definition.energyChance > BlRandom_NextFloat(0.0f, 1.0f))
        blSingleton<LootManager>::Instance()->AddReward(loot, DPlayer::kPlayerRewardEnergy,
            BlRandom_NextInt(m_definition.energyMin, m_definition.energyMax), 1, position.x, 700);
    if (blSingleton<ZFEventManager>::Instance()->IsAnEventActive()) {
        // both branches are the same.
        if (m_definition.bossRegen == 0)
            blSingleton<LootManager>::Instance()->AddReward(loot, DPlayer::kPlayerRewardEvent,
                BlRandom_NextInt(m_definition.eventMin, m_definition.eventMax), 1, position.x, 700);
        else
            blSingleton<LootManager>::Instance()->AddReward(loot, DPlayer::kPlayerRewardEvent,
                BlRandom_NextInt(m_definition.eventMin, m_definition.eventMax), 1, position.x, 700);
    }
    u32 rare = blSingleton<ZfRareSpawn>::Instance()->GetDropRareSpawn(nullptr,
        blSingleton<EpisodeManager>::Instance()->GetCurrentEpisode(),
        blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash());
    if (rare != 0) {
        LootManager* manager = blSingleton<LootManager>::Instance();
        manager->AddLootItem(loot, rare, 1, 1, 1, GetSceneObject()->GetWorldPos(1).x, 0);
    }
    for (u32 i = 0; i <= 2; i++) {
        zamf::SLootPool* pool = &m_definition.pools[i];
        if (!(pool->chance > BlRandom_NextFloat(0.0f, 1.0f)))
            continue;
        u32 roll = BlRandom_NextInt(0, 99);
        u32 item = 0;
        u32 count = 0;
        for (u32 j = 0; j < pool->numObjects; j++) {
            if (item != 0)
                continue;
            if (roll < pool->objects[j].weight) {
                count = pool->count;
                item = pool->objects[j].id;
            } else {
                roll -= pool->objects[j].weight;
            }
        }
        if (item == 0)
            continue;
        u32 metatype = blSingleton<LocationManager>::Instance()->GetLootMetatype(item);
        LootManager* manager = blSingleton<LootManager>::Instance();
        if (metatype == kMetatype_Weapon || metatype == kMetatype_Equipment)
            manager->AddLootItem(loot, item, 1, 1, 1, GetSceneObject()->GetWorldPos(1).x, 0);
        else
            manager->AddLootItem(loot, item, count, 1, 1, GetSceneObject()->GetWorldPos(1).x, 0);
    }
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, (u32)-1);
    blSingleton<blTimer>::Instance()->AddDelay(500, this, &DEnemy::OnLootDropped, nullptr, 0);
}

// 00171e30
void DEnemy::Die()
{
    if (GetSceneObject()->GetLevelObject() == nullptr)
        return;
    zfCombatController* combat = blSingleton<zfCombatController>::Instance();
    if (combat->IsActive() && blSingleton<zfCombatController>::Instance()->IsEnemy(this)) {
        blSingleton<zfCombatController>::Instance()->SetTargetEnemy(nullptr);
        blSingleton<zfCombatController>::Instance()->RequestShutdown();
    }
    CharacterWrapper::Die();
    GetApp()->FlagDirty();
}

// 00171ec0
int DEnemy::IsAlive()
{
    return CharacterWrapper::IsAlive();
}

// 00171ed8
void DEnemy::OnLootDropped(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->SetEnemyDying(0);
}

// 00171ef4
void DEnemy::ChooseIdleAnimation()
{
    CharacterWrapper::ChooseIdleAnimation();
}

// 00171f08: a touched enemy starts combat if no other live enemy on its side is nearer the player.
void DEnemy::OnTouchEnemy(blEvent* event)
{
    if (blSingleton<EpisodeManager>::Instance()->IsEnemyTouchIgnored() != 0 || IsAlive() == 0 ||
        GetAttributeValue(kAttributeHealth) == 0)
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive())
        return;
    blGuardedArray<DEnemy*, 8> enemies;
    BlMemZero(enemies.GetData(), sizeof(enemies));
    u32 count = GetLiveEnemies(&enemies);
    bool nearest = true;
    blVec2 player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->GetWorldPos(1);
    blVec2 self = GetSceneObject()->GetWorldPos(1);
    bool left = player.x < self.x;
    f32 distance = BlAbs(player.x - self.x);
    for (u32 i = 0; i < count; i++) {
        if (enemies[i] == this)
            continue;
        blVec2 other = enemies[i]->GetSceneObject()->GetWorldPos(1);
        f32 offset = player.x - other.x;
        if ((!(offset > 0.0f) || !left) && (!(offset < 0.0f) || left)) {
            if (BlAbs(offset) < distance) {
                nearest = false;
                i = count;
            }
        }
    }
    if (nearest && !blSingleton<zfCombatController>::Instance()->IsActive()) {
        blSingleton<zfCombatController>::Instance()->SetTargetEnemy(this);
        blSingleton<zfCombatController>::Instance()->Activate();
    }
}

// 00172164
int DEnemy::GetNumEnemies()
{
    return blSingleton<blObjectManager>::Instance()->GetNumActiveObjectsByMetatype(kMetatype_Zombie);
}

// 00172190: the visible zombies whose spawn is live.
u32 DEnemy::GetLiveEnemies(blGuardedArray<DEnemy*, 8>* enemies)
{
    u32 count = 0;
    blObjectManager::LevelObjectPool* pool =
        blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Zombie);
    blLevelObject* object = nullptr;
    while (pool->IterationHasNext(object)) {
        object = pool->IterationNext(object);
        blObjComponent* component = object->GetComponent(kDecoratorComponent_Name);
        CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
        DEnemy* enemy = character->GetHeadDecorator()->As<DEnemy>(nullptr);
        SSpawnSaveData* spawn = character->GetSpawnData();
        if (spawn == nullptr)
            continue;
        if (spawn->unknown14 != 0 && character->GetSceneObject()->IsVisible(0) != 0)
            (*enemies)[count++] = enemy;
    }
    return count;
}

// 00172294: copies the definition in.
void DEnemy::LinkToDef(u32 enemy)
{
    for (u32 i = 0; i < s_numDefinitions; i++) {
        if (s_pDefinitions[i].id == enemy) {
            memcpy(&m_definition, &s_pDefinitions[i], sizeof(SEnemyDefinition));
            return;
        }
    }
}

// 0017231c
void DEnemy::ReleaseEnemyDefs()
{
    if (s_pDefinitions != nullptr)
        free(s_pDefinitions);
    s_pDefinitions = nullptr;
}

// 0017234c: the definitions, with each attack's settings filled in from the attack table by id.
int DEnemy::ReadInEnemyDefs()
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    int error = BlResourceMgr_LoadBlFile("enemy_attacks.zfea", 0x4145465a, 1, buffer, nullptr);
    if (error != 0)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    u32 numAttacks = data[0];
    SAttack* attacks = (SAttack*)malloc(numAttacks * 0x14);
    BlMemCpy(attacks, data + 1, numAttacks * 0x14);
    BlMutableBuffer_Clear(buffer);
    error = BlResourceMgr_LoadBlFile("enemy_defs.zfed", 0x4445465a, 9, buffer, nullptr);
    if (error != 0)
        return error;
    data = (u32*)BlMutableBuffer_GetData(buffer);
    u32 count = data[0];
    SEnemyDefinition* definitions = (SEnemyDefinition*)malloc(count * 0x34c);
    BlMemCpy(definitions, data + 1, count * 0x34c);
    for (u32 i = 0; i < count; i++) {
        for (u32 j = 0; j < definitions[i].numAttacks; j++) {
            u32 id = definitions[i].attacks[j].id;
            for (u32 k = 0; k < numAttacks; k++) {
                if (attacks[k].id == id) {
                    definitions[i].attacks[j].animation = attacks[k].animation;
                    definitions[i].attacks[j].damage = attacks[k].damage;
                    definitions[i].attacks[j].ranged = attacks[k].ranged;
                    definitions[i].attacks[j].unknown4 = attacks[k].unknown4;
                }
            }
        }
    }
    s_numDefinitions = count;
    s_pDefinitions = definitions;
    BlMutableBuffer_Destroy(buffer);
    if (attacks != nullptr)
        free(attacks);
    return 0;
}

// 001725f8: pulls the nearest live enemy (or the only one, if hurt) next to the player.
void DEnemy::CheckAggroEnemies()
{
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    blGuardedArray<DEnemy*, 8> enemies;
    BlMemZero(&enemies, sizeof(enemies));
    u32 live = GetLiveEnemies(&enemies);
    u32 count = GetNumEnemies();
    if (live == 0)
        return;
    if (live == 1) {
        for (u32 i = 0; i < count; i++) {
            if (enemies[i]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 == 0)
                continue;
            if (enemies[i]->GetAttributeValue(kAttributeHealth) < enemies[i]->GetAttributeValue(kAttributeMaxHealth)) {
                int range = enemies[i]->As<CharacterBase>(nullptr)->CheckRange(player, 1);
                enemies[i]->GetSceneObject()->SetPosition((f32)(range * 244), 0.0f);
            }
            return;
        }
        return;
    }
    int best = 20;
    u32 nearest = (u32)-1;
    for (u32 i = 0; i < count; i++) {
        if (enemies[i]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 == 0)
            continue;
        int range = enemies[i]->As<CharacterBase>(nullptr)->CheckRange(player, 1);
        if (BlAbs(range) <= BlAbs(best)) {
            nearest = i;
            best = range;
        }
    }
    if (nearest == (u32)-1)
        return;
    if (enemies[nearest]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 == 0)
        return;
    if (enemies[nearest]->GetAttributeValue(kAttributeHealth) < enemies[nearest]->GetAttributeValue(kAttributeMaxHealth))
        enemies[nearest]->GetSceneObject()->SetPosition((f32)(best * 244), 0.0f);
}

// 001728c8: each live enemy closes in for the time away; nearer ones on the same side hold back the rest.
void DEnemy::UpdateEnemies(u32 seconds, int unused)
{
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    blGuardedArray<DEnemy*, 8> enemies;
    BlMemZero(&enemies, sizeof(enemies));
    u32 live = GetLiveEnemies(&enemies);
    u32 count = GetNumEnemies();
    if (live == 0)
        return;
    if (live == 1) {
        for (u32 i = 0; i < count; i++) {
            if (enemies[i]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 != 0)
                enemies[i]->ProcessTimePassage(seconds, 0);
        }
    }
    int ranges[8];
    u32 ranks[8];
    for (u32 i = 0; i < count; i++) {
        if (enemies[i]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 == 0)
            continue;
        ranges[i] = enemies[i]->As<CharacterBase>(nullptr)->CheckRange(player, 1);
        f32 x = player->GetWorldPos(1).x;
        if (x < enemies[i]->GetSceneObject()->GetWorldPos(1).x)
            ranges[i] = ranges[i] - 1;
        else
            ranges[i] = ranges[i] + 1;
    }
    for (u32 i = 0; i < count; i++) {
        if (enemies[i]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 == 0)
            continue;
        ranks[i] = 0;
        for (u32 j = 0; j < count; j++) {
            if (j == i)
                continue;
            if (enemies[j]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 == 0)
                continue;
            if (ranges[i] < 0 && ranges[j] < 1) {
                if (ranges[i] < ranges[j])
                    ranks[i]++;
            } else if (ranges[i] > 0 && ranges[j] >= 0 && ranges[j] < ranges[i]) {
                ranks[i]++;
            }
        }
    }
    for (u32 i = 0; i < count; i++) {
        if (enemies[i]->As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 != 0)
            enemies[i]->ProcessTimePassage(seconds, ranks[i]);
    }
}

// 00172c2c: moves toward the player by the time away; the front enemy hits the player for each hour (4% of
// max health an hour, never below a fifth).
void DEnemy::ProcessTimePassage(u32 seconds, u32 rank)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blSceneObject* playerScene = player->GetSceneObject();
    blSceneObject* scene = GetSceneObject();
    SSpawnSaveData* spawn = As<CharacterBase>(nullptr)->GetSpawnData();
    if (spawn->regenTime == 0)
        return;
    u32 elapsed = (u32)(BlSecondsSinceReferenceDate(0) - (f64)spawn->regenTime);
    u32 away = seconds;
    if (elapsed < seconds)
        away = elapsed;
    int hours = away / 3600;
    int range = As<CharacterBase>(nullptr)->CheckRange(playerScene, 1);
    int direction = range < 1 ? -1 : 1;
    u32 distance = BlAbs(range);
    if (rank < distance) {
        blVec2 position = scene->GetPosition();
        position.x = position.x + (f32)((int)(distance - rank) * direction * 244);
        scene->SetPosition(position.x, position.y);
    }
    if (rank != 0 || hours == 0)
        return;
    spawn->regenTime = (u32)BlSecondsSinceReferenceDate(0);
    int health = player->GetAttributeValue(kAttributeHealth);
    int floor = player->GetAttributeValue(kAttributeMaxHealth) / 10;
    f32 perHour = (f32)player->GetAttributeValue(kAttributeMaxHealth) * 0.04f;
    floor = floor * 2;
    player->m_unknown264 = 0;
    if (floor < health) {
        player->ModifyAttribute(kAttributeHealth, -(int)((f32)hours * perHour), 0);
        if (player->GetAttributeValue(kAttributeHealth) < floor)
            player->SetAttribute(kAttributeHealth, floor);
        player->m_unknown264 = health - player->GetAttributeValue(kAttributeHealth);
    }
    player->m_unknown260 = 1;
    PrepareAttack(player);
}

// 00172ea8
void DEnemy::KillAll()
{
    blGuardedArray<DEnemy*, 8> enemies;
    u32 count = GetLiveEnemies(&enemies);
    for (u32 i = 0; i < count; i++) {
        enemies[i]->RemoveAllEventCallbacks();
        enemies[i]->TakeHit(enemies[i]->GetAttributeValue(kAttributeHealth), 0, 1, 1.0f);
    }
}

// 00172f34
void DEnemy::OnRecycled(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->RefreshLocation();
}

// 00172f4c
void DEnemy::SetLocked(int locked)
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    episodes->GetActiveEpisodeSaveData()->enemiesLocked = locked;
    if (episodes->GetCurrentLocationHash() == (u32)BlHash("city2.zflf") &&
        episodes->GetVariable(BlHash("red_help")) == 1)
        episodes->HandleTutorialZombie(locked);
    if (locked == 0) {
        blLevelObject* object = nullptr;
        blObjectManager::LevelObjectPool* pool =
            blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Zombie);
        while (pool->IterationHasNext(object)) {
            object = pool->IterationNext(object);
            blSingleton<blEffectManager>::Instance()->EnableButton(object->GetSceneObject(), (u32)-1);
        }
    }
}

// 0017304c
int DEnemy::IsLocked()
{
    return blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->enemiesLocked;
}

// 0017e8c8
void DEnemy::Stagger()
{
    m_shielded = 0;
    m_staggered = 1;
}

// 0019c9ac
char** DEnemy::GetNamePtr()
{
    return As<CharacterBase>(nullptr)->GetNamePtr();
}
