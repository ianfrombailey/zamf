// the enemy decorator (decorator_enemy.cpp).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "character_wrapper.h"

class blSceneObject;
class blEvent;

namespace zamf {
// a loot pool entry: an item and its weight out of 100.
struct SLootPoolObject {
    u32 id;     // 0x0
    u32 weight; // 0x4
};

// a loot pool: rolled once by its chance, then one object picked by weight. ARM size 0x4c.
struct SLootPool {
    blGuardedArray<SLootPoolObject, 8> objects; // 0x00
    f32 chance;                                // 0x40: 0 marks an empty pool
    u32 count;                                 // 0x44: how many of a non weapon item
    u32 numObjects;                            // 0x48
};

// a level's enemy tuning (ObjectFactory::GetEnemyPropertiesForLevel). ARM size 0x594.
struct SEnemyGenerationProperties {
    u32 unknown0;                 // 0x000
    u32 healthBonusMin;           // 0x004
    u32 healthBonusMax;           // 0x008
    u32 bossHealthBonus;          // 0x00c
    f32 unknown10[3];             // 0x010: added to the attack attribute
    int cashMin;                  // 0x01c
    int cashMax;                  // 0x020
    int xpMin;                    // 0x024
    int xpMax;                    // 0x028
    u32 eventMin;                 // 0x02c
    u32 eventMax;                 // 0x030
    SLootPool pools[3];           // 0x034
    u8 hitRewards[0x40];          // 0x118: copied over the definition's first four hit rewards
    int bossCashMin;              // 0x158
    int bossCashMax;              // 0x15c
    int bossXpMin;                // 0x160
    int bossXpMax;                // 0x164
    u32 bossEventMin;             // 0x168
    u32 bossEventMax;             // 0x16c
    u8 m_pad170[0x300];
    SLootPool bossPools[3];       // 0x470
    u8 bossHitRewards[0x40];      // 0x554
};
CHECK_OFFSET(SEnemyGenerationProperties, pools, 0x34);
CHECK_OFFSET(SEnemyGenerationProperties, bossPools, 0x470);
CHECK_SIZE(SEnemyGenerationProperties, 0x594);
} // namespace zamf

class DEnemy : public CharacterWrapper {
public:
    // a weakness: an attack element and its damage multiplier.
    struct SWeakness {
        u32 type;       // 0x0: "fire", "electric", "poison", "frost", "normal"
        f32 multiplier; // 0x4
    };
    // an attack (enemy_attacks.zfea record, by id). ARM size 0x14.
    struct SAttack {
        u32 id;       // 0x00
        u32 unknown4; // 0x04
        u32 ranged;   // 0x08: nonzero for an attack from range
        u32 animation; // 0x0c: its end animation is the next id
        u32 damage;    // 0x10: added to the level tuning float of the same index
    };
    // a reward rolled on each hit while in combat: "exp", "energy", "cash", "health", "event", "gold" or an item.
    struct SHitReward {
        u32 type;   // 0x0
        f32 chance; // 0x4
        u32 min;    // 0x8
        u32 max;    // 0xc
    };
    // an enemy_defs.zfed record. ARM size 0x34c.
    struct SEnemyDefinition {
        u32 id;                                  // 0x000
        blGuardedArray<int, 16> attributes;      // 0x004: by ICharacter attribute
        f32 retaliateChance;                     // 0x044
        u32 numAttacks;                          // 0x048
        blGuardedArray<SAttack, 5> attacks;      // 0x04c
        blGuardedArray<SWeakness, 5> weaknesses; // 0x0b0
        u8 m_padD8[0xc];
        int bossRegen;                           // 0x0e4: a boss (regenerates while away, own level tuning)
        int xpMin;                               // 0x0e8
        int xpMax;                               // 0x0ec
        int cashMin;                             // 0x0f0
        int cashMax;                             // 0x0f4
        int energyMin;                           // 0x0f8
        int energyMax;                           // 0x0fc
        u32 eventMin;                            // 0x100
        u32 eventMax;                            // 0x104
        f32 xpChance;                            // 0x108
        f32 cashChance;                          // 0x10c
        f32 energyChance;                        // 0x110
        char name[0x20];                         // 0x114: a string table key
        zamf::SLootPool pools[6];                // 0x134
        SHitReward hitRewards[5];                // 0x2fc
    };

    DEnemy(ICharacter* decorated);
    ~DEnemy() override;
    void SetName(const char* name);
    SEnemyDefinition* GetEnemyDefinition();
    blSceneObject* GetSceneObject();
    void Reset() override;
    static SEnemyDefinition* GetEnemyDefinition(u32 enemy);
    void Init() override;
    void PrepareAttack(ICharacter* target);
    void Attack(ICharacter* target) override;
    bool ShouldStartQTE();
    // 00170b60: never.
    static int ShouldDoEnemyQTE() { return 0; }
    void OnEffectAnimationEnd(blEvent* event);
    void React(u32 type, int value, u32 data) override;
    void TakeHit(u32 attack, u32 damage, int critical, f32 scale) override;
    void TakeHitComplete(blEvent* event);
    int ShouldRetalliate();
    void SpawnLoot();
    void Die() override;
    int IsAlive() override;
    void OnLootDropped(blEvent* event);
    void ChooseIdleAnimation() override;
    void OnTouchEnemy(blEvent* event);
    static int GetNumEnemies();
    static u32 GetLiveEnemies(blGuardedArray<DEnemy*, 8>* enemies);
    void LinkToDef(u32 enemy);
    static void ReleaseEnemyDefs();
    static int ReadInEnemyDefs();
    static void CheckAggroEnemies();
    static void UpdateEnemies(u32 seconds, int unused);
    void ProcessTimePassage(u32 seconds, u32 rank);
    static void KillAll();
    void OnRecycled(blEvent* event);
    static void SetLocked(int locked);
    static int IsLocked();
    // 0017e888: the shield breaks and costs 10 of attribute 3.
    void BreakShield()
    {
        m_shielded = 0;
        ModifyAttribute((ECharacterAttribute_Type)3, -10, 0);
    }
    // 0017e8b4
    void Penetrate() { m_shielded = 0; }
    void Stagger();
    char** GetNamePtr();

    static u32 s_numDefinitions;
    static SEnemyDefinition* s_pDefinitions;

    f32 m_unknown19C[3];          // +19c: the level tuning's floats plus the attack attribute
    u32 m_unknown1A8;             // +1a8
    SEnemyDefinition m_definition; // +1ac: a copy of the enemy's definition
    u32 m_attackAnimation;        // +4f8: the attack animation (its end is the next id)
    int m_staggered;              // +4fc
    int m_shielded;               // +500: the shield is up
};
CHECK_OFFSET(DEnemy::SEnemyDefinition, attacks, 0x4c);
CHECK_OFFSET(DEnemy::SEnemyDefinition, bossRegen, 0xe4);
CHECK_OFFSET(DEnemy::SEnemyDefinition, pools, 0x134);
CHECK_SIZE(DEnemy::SEnemyDefinition, 0x34c);
CHECK_OFFSET(DEnemy, m_unknown19C, 0x19c);
CHECK_OFFSET(DEnemy, m_definition, 0x1ac);
CHECK_OFFSET(DEnemy, m_shielded, 0x500);
