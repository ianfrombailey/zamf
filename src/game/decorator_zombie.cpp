#include "decorator_zombie.h"
#include "Decomp.h"
#include "achievement_manager.h"
#include "character_base.h"
#include "decorator_enemy.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "zamf_utilities.h"
#include "zf_combatcontroller.h"
#include "bl_func.h"
#include "bl_random.h"
#include "bl_sessionm.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"

// 0040e670..0040e698: static init 00194c48, after zamf_utilities.h's statics.
static u32 s_walkStart = BlHash("walk_start");
static u32 s_runCycle = BlHash("run_cycle");
static u32 s_walkEnd = BlHash("walk_end");
static u32 s_swipe = BlHash("swipe_1");
static u32 s_bite = BlHash("bite_1");
static u32 s_criticalAttack = BlHash("critical_attack_1");
static u32 s_attackUpdate = BlHash("attack_update");
static u32 s_swipe2 = BlHash("swipe_1");
static u32 s_bite2 = BlHash("bite_1");
static u32 s_swipe3 = BlHash("swipe_1");
static u32 s_bite3 = BlHash("bite_1");

// 001909c8
blSceneObject* DZombie::GetSceneObject()
{
    return As<CharacterBase>(nullptr)->GetSceneObject();
}

// 001909e8
blLevelObject* DZombie::GetLevelObject()
{
    return As<CharacterBase>(nullptr)->GetLevelObject();
}

// 001930e8: no callers.
static DZombie::SMorphFrame L_MakeMorphFrame(u32 count, u32 sprite0, u32 sprite1, u32 sprite2, u32 sprite3, f32 x,
    f32 y, f32 angle)
{
    DZombie::SMorphFrame frame;
    frame.count = count;
    frame.sprites[0] = sprite0;
    frame.sprites[1] = sprite1;
    frame.sprites[2] = sprite2;
    frame.sprites[3] = sprite3;
    frame.x = x;
    frame.y = y;
    frame.angle = angle;
    return frame;
}

// 0019312c: one sprite; the rest of the array is left as it was.
static DZombie::SMorphFrame L_MakeMorphFrame(u32 sprite, f32 x, f32 y, f32 angle)
{
    blGuardedArray<u32, 4> sprites;
    sprites[0] = sprite;
    DZombie::SMorphFrame frame;
    frame.count = 1;
    frame.sprites = sprites;
    frame.x = x;
    frame.y = y;
    frame.angle = angle;
    return frame;
}

// 00193178
DZombie::DZombie(ICharacter* decorated)
    : CharacterWrapper(decorated)
{
    m_pTarget = nullptr;
    m_attack = 0;
    m_numMorphFrames = 0;
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->AddEventCallback(0x1450, this, &DZombie::OnPlayerDying,
        nullptr);
    // a head group is built and not used.
    blGuardedArray<u32, 4> head;
    u32 count = 1;
    head[0] = BlHash("head");
    head[count++] = BlHash("eye_boy");
    head[count++] = BlHash("eye_girl");
    static const char* const s_parts[] = {"jaw", "armright1", "legright1", "legleft2", "legright2"};
    for (u32 i = 0; i < 5; i++) {
        SMorphFrame& frame = m_morphFrames[m_numMorphFrames++];
        u32 sprite = BlHash(s_parts[i]);
        f32 x = BlRandom_NextFloat(-100.0f, 100.0f);
        f32 y = BlRandom_NextFloat(-100.0f, 100.0f);
        f32 angle = BlRandom_NextFloat(-30.0f, 30.0f);
        frame = L_MakeMorphFrame(sprite, x, y, angle);
    }
}

// 00193550
void DZombie::Init()
{
    CharacterWrapper::Init();
    GetSceneObject()->AddEventCallback(0x12c, As<CharacterBase>(nullptr), &CharacterBase::IdleAnimationCompleteCallback,
        nullptr);
    AdjustBoundingBox();
}

// 001935b8 (00193640 deleting)
DZombie::~DZombie()
{
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->RemoveEventCallback(0x1450, this, &DZombie::OnPlayerDying);
}

// 00193660: picks a random attack that suits the range (melee next to the target, ranged otherwise).
void DZombie::Attack(ICharacter* target)
{
    if (As<CharacterBase>(nullptr)->GetSpawnData()->unknown14 == 0) {
        blSingleton<zfCombatController>::Instance()->RequestShutdown();
        blSingleton<zfCombatController>::Instance()->OnZombieAttackEnd(nullptr);
        return;
    }
    CharacterBase* targetBase = target->As<CharacterBase>(nullptr);
    blSceneObject* scene = GetSceneObject();
    DEnemy::SEnemyDefinition* definition = As<DEnemy>(nullptr)->GetEnemyDefinition();
    m_attack = BlRandom_NextUInt(0, definition->numAttacks - 1);
    int range = As<CharacterBase>(nullptr)->CheckRange(targetBase->GetSceneObject(), 1);
    u32 tries = 1;
    if (range == 0) {
        while (definition->attacks[m_attack].ranged != 0 && tries <= definition->numAttacks) {
            tries++;
            m_attack = BlRandom_NextUInt(0, definition->numAttacks - 1);
        }
        if (definition->attacks[m_attack].ranged != 0) {
            for (u32 i = 0; i < definition->numAttacks; i++) {
                if (definition->attacks[i].ranged == 0) {
                    m_attack = i;
                    break;
                }
            }
            if (definition->attacks[m_attack].ranged != 0) {
                blSingleton<zfCombatController>::Instance()->OnZombieAttackEnd(nullptr);
                return;
            }
        }
    } else {
        while (definition->attacks[m_attack].ranged == 0 && tries <= definition->numAttacks) {
            tries++;
            m_attack = BlRandom_NextUInt(0, definition->numAttacks - 1);
        }
        if (definition->attacks[m_attack].ranged == 0) {
            for (u32 i = 0; i < definition->numAttacks; i++) {
                if (definition->attacks[i].ranged != 0) {
                    m_attack = i;
                    break;
                }
            }
            if (definition->attacks[m_attack].ranged == 0) {
                blSingleton<zfCombatController>::Instance()->OnZombieAttackEnd(nullptr);
                return;
            }
        }
    }
    As<DEnemy>(nullptr)->m_attackAnimation = definition->attacks[m_attack].animation;
    m_pTarget = target;
    scene->ClearAnimationQueue();
    scene->QueueAnimation(definition->attacks[m_attack].animation, 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    scene->QueueAnimation(definition->attacks[m_attack].animation + 1, 0.0f, 1, blSceneObject::kBl2DAnimState0,
        (u32)-1);
    target->React(definition->attacks[m_attack].animation, 0, 0);
    scene->AddEventCallback(0x12c, this, &DZombie::OnAttackPartTwo, nullptr);
    scene->AddEventCallback(0x12e, blSingleton<zfCombatController>::Instance(), &zfCombatController::OnZombieAttackEnd,
        nullptr);
    u32 sound = 0;
    if (definition->attacks[m_attack].animation == s_swipe) {
        u32 pick = BlRandom_NextUInt(1, 3);
        if (pick == 2)
            sound = BlHash("ZAMF_ZombieSwipe13.wav");
        else if (pick == 3)
            sound = BlHash("ZAMF_ZombieSwipe11.wav");
        else if (pick == 1)
            sound = BlHash("ZAMF_ZombieSwipe1.wav");
    } else if (definition->attacks[m_attack].animation == s_bite) {
        if (BlRandom_NextUInt(1, 1) == 1)
            sound = BlHash("ZAMF_ZombieBite.wav");
    } else if (definition->attacks[m_attack].animation == (u32)BlHash("spit_1")) {
        sound = BlHash("ZAMF_RatBlech.wav");
    } else {
        u32 pick = BlRandom_NextUInt(1, 2);
        if (pick == 1)
            sound = BlHash("ZAMF_CriticalHit1.wav");
        else if (pick == 2)
            sound = BlHash("ZAMF_CriticalHit2.wav");
    }
    blSingleton<blSoundManager>::Instance()->Play(sound, 0, 0);
    CharacterWrapper::Attack(target);
}

// 00193bdc: the hit lands; with no target the combat ends first and the target is still used (faithful).
void DZombie::OnAttackPartTwo(blEvent* event)
{
    GetSceneObject()->RemoveEventCallback(0x12c, this, &DZombie::OnAttackPartTwo);
    if (m_pTarget == nullptr) {
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->ClearCombat();
        blSingleton<zfCombatController>::Instance()->OnZombieAttackEnd(nullptr);
    }
    DEnemy* enemy = As<DEnemy>(nullptr);
    f32 damage = (f32)enemy->GetEnemyDefinition()->attacks[m_attack].damage;
    if (m_attack == 0)
        damage = damage + enemy->m_unknown19C[0];
    else if (m_attack == 1)
        damage = damage + enemy->m_unknown19C[1];
    else if (m_attack == 2)
        damage = damage + enemy->m_unknown19C[2];
    u32 animation = static_cast<blAnimationEvent*>(event)->m_animation;
    int critical = animation == (u32)BlHash("bigswipe_1") || animation == (u32)BlHash("bigbite_1") ||
            animation == (u32)BlHash("critical_attack_1")
        ? 1
        : 0;
    m_pTarget->TakeHit(BlRound(damage), 0, critical, 1.0f);
}

// 00193d88
int DZombie::IsAlive()
{
    return CharacterWrapper::IsAlive();
}

// 00193da0
void DZombie::Die()
{
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->RemoveEventCallback(0x1450, this, &DZombie::OnPlayerDying);
    blSceneObject* scene = GetSceneObject();
    ClearPersistence();
    blSingleton<zfCombatController>::Instance()->TargetDied();
    u32 death = BlRandom_NextUInt(1, 4);
    u32 sound = BlHash("ZAMF_ZombieExplosion3.wav");
    char name[0x20];
    BlStrPrintf(__FILE__, __LINE__, name, 0x20, "death0%u", death);
    u32 animation = BlHash(name);
    if (scene->HasAnim(animation) == 0) {
        death = 1;
        animation = BlHash("death01");
    }
    if (death == 2) {
        sound = BlHash("ZAMF_ZombieDeathHead.wav");
    } else if (death == 3) {
        sound = BlHash("ZAMF_ZombieDeathBounce.wav");
        scene->ClearAnimationQueue();
    } else if (death == 4) {
        sound = BlHash("ZAMF_ZombieDeath.wav");
    }
    if (BlHash(GetSceneObject()->GetBl2DInfo()->name) == BlHash("bosszombie.bl2d"))
        sound = BlHash("ZAMF_BossDeath.wav");
    else if (BlHash(GetSceneObject()->GetBl2DInfo()->name) == BlHash("animalzombie.bl2d"))
        sound = BlHash("ZAMF_RatDeath.wav");
    blSingleton<blSoundManager>::Instance()->Play(sound, 0, 0);
    scene->QueueAnimation(animation, 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    scene->AddEventCallback(0x12e, this, &DZombie::OnReadyToDie, nullptr);
    scene->RemoveEventCallback(0x12c, As<CharacterBase>(nullptr), &CharacterBase::IdleAnimationCompleteCallback);
    As<DEnemy>(nullptr)->SpawnLoot();
    blLevelObject* object = GetLevelObject();
    SSpawnSaveData* spawn = As<CharacterBase>(nullptr)->GetSpawnData();
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    episodes->EntityKilled(BlHash("zombie"));
    episodes->EntityKilled(object->GetType());
    episodes->EntityKilled(spawn->enemy);
    episodes->GetPlayer()->AddEnemyKilled();
    episodes->GetScoringData()->values[2]++;
    // the spawn comes back after its respawn time.
    spawn->unknown8 = (u32)(BlSecondsSinceReferenceDate(0) + (f64)spawn->unknown1C);
    spawn->unknown14 = 0;
    GetSceneObject()->SetTouchable(0);
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    f32 health = (f32)player->CharacterWrapper::GetAttributeValue(kAttributeHealth);
    if (health / (f32)player->GetAttributeValue(kAttributeMaxHealth) <= 0.15f) {
        blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("kill_zombie_lowhealth"));
        f32 progress = (f32)blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("kill_zombie_lowhealth"));
        blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_DANGER", progress);
        BlSessionM_LogAction("ZAMF_DANGER");
    }
    u32 resource = BlHash(GetSceneObject()->GetResourceName());
    if ((u32)BlHash("zombie.bl2d") == resource)
        blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("kill_regular"));
    else if ((u32)BlHash("animalzombie.bl2d") == resource)
        blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("kill_animal"));
    else if ((u32)BlHash("bosszombie.bl2d") == resource)
        blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("kill_bloated"));
    if (DEnemy::GetEnemyDefinition(spawn->enemy) != nullptr && DEnemy::GetEnemyDefinition(spawn->enemy)->bossRegen != 0)
        blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("kill_boss"));
    blSingleton<AchievementManager>::Instance()->RaiseFlag(spawn->enemy);
    blSingleton<AchievementManager>::Instance()->RaiseFlag(object->GetType());
    blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("kill_zombie"));
    f32 slaughter = (f32)blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("kill_zombie")) / 500.0f;
    blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_SLAUGHTER", slaughter);
    if (blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("kill_zombie")) != 0 &&
        blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("kill_zombie")) % 100 == 0)
        BlSessionM_LogAction("ZAMF_SLAUGHTER");
    blSingleton<EpisodeManager>::Instance()->RefreshLocation();
}

// 0019445c
void DZombie::OnReadyToDie(blEvent* event)
{
    u32 animation = static_cast<blAnimationEvent*>(event)->m_animation;
    if (animation < (u32)BlHash("death01") || (u32)BlHash("death04") < animation)
        return;
    GetSceneObject()->RemoveEventCallback(0x12e, this, &DZombie::OnReadyToDie);
    CharacterWrapper::Die();
    blSingleton<EpisodeManager>::Instance()->RefreshLocation();
}

// 001944f8: the rat's bounds sit to its facing side.
void DZombie::AdjustBoundingBox()
{
    if (GetSceneObject() == nullptr ||
        BlHash(GetSceneObject()->GetBl2DInfo()->name) != BlHash("animalzombie.bl2d"))
        return;
    if (!GetSceneObject()->IsFlippedX()) {
        GetSceneObject()->OffsetBounds(blVec2{140.0f, -100.0f});
        GetSceneObject()->AdjustBounds(-70.0f, -80.0f);
    } else {
        GetSceneObject()->OffsetBounds(blVec2{-140.0f, -100.0f});
        GetSceneObject()->AdjustBounds(70.0f, -80.0f);
    }
}

// 00194604
void DZombie::ChooseIdleAnimation()
{
    CharacterWrapper::ChooseIdleAnimation();
    AdjustBoundingBox();
}

// 00194620
void DZombie::React(u32 type, int value, u32 data)
{
    CharacterWrapper::React(type, value, data);
}

// 0019463c
void DZombie::TakeHit(u32 attack, u32 damage, int critical, f32 scale)
{
    CharacterWrapper::TakeHit(attack, damage, critical, scale);
}

// 0019465c
void DZombie::OnPlayerDying(blEvent* event)
{
    ClearPersistence();
}

// 00194670
void DZombie::ClearPersistence() {}
