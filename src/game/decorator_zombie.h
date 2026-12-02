// the zombie decorator (decorator_zombie.cpp).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "character_wrapper.h"

class blEvent;
class blLevelObject;
class blSceneObject;

class DZombie : public CharacterWrapper {
public:
    // a pose offset for a group of sprites (names weak). ARM size 0x20.
    struct SMorphFrame {
        u32 count;                      // 0x00: sprites used
        blGuardedArray<u32, 4> sprites; // 0x04
        f32 x;                          // 0x14
        f32 y;                          // 0x18
        f32 angle;                      // 0x1c
    };

    blSceneObject* GetSceneObject();
    blLevelObject* GetLevelObject();
    DZombie(ICharacter* decorated);
    void Init() override;
    ~DZombie() override;
    void Attack(ICharacter* target) override;
    void OnAttackPartTwo(blEvent* event);
    int IsAlive() override;
    void Die() override;
    void OnReadyToDie(blEvent* event);
    void AdjustBoundingBox();
    void ChooseIdleAnimation() override;
    void React(u32 type, int value, u32 data) override;
    void TakeHit(u32 attack, u32 damage, int critical, f32 scale) override;
    void OnPlayerDying(blEvent* event);
    static void ClearPersistence();

    ICharacter* m_pTarget;                      // +19c: the attack's target
    u32 m_attack;                               // +1a0: the attack's index in the definition
    u32 m_numMorphFrames;                       // +1a4
    blGuardedArray<SMorphFrame, 8> m_morphFrames; // +1a8
};
CHECK_OFFSET(DZombie, m_pTarget, 0x19c);
CHECK_OFFSET(DZombie, m_morphFrames, 0x1a8);
