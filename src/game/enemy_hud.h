// the enemy hud (enemy_hud.cpp): the enemy plate, the combat options, the belt and the quick time button.
#pragma once

#include "bloo/bl_event.h"
#include "bl_guardedarray.h"
#include "bloo/bl_hud.h"
#include "decorator_player.h"
#include "item_components.h"
#include "location_manager.h"

class DEnemy;

namespace zamf {
// a quick time action of the combat controller (only the members the hud reads).
struct SQuickAction {
    u32 unknown0;      // 0x00
    u32 cost;          // 0x04
    u32 unknown8;      // 0x08
    u32 unknownC;      // 0x0c
    u32 attackID;      // 0x10: an attack hash ("double_hit", "dodge", ...)
    f32 time;          // 0x14: duration
    f32 chance;        // 0x18: 0..1
    const char* description; // 0x1c: a string key
};
} // namespace zamf

class blLevelObject;
class blSceneObject;

class EnemyHud : public Hud {
public:
    EnemyHud();
    // 0017e9ac
    void SetLuckyQTE() { m_luckyQTE = 1; }
    virtual ~EnemyHud();
    void Init() override;

    void UpdatePosition();
    void SetEnemy(DEnemy* enemy, int right);
    void UpdateCombatOptions(const blGuardedArray<zamf::SAttackType, 5>& attacks, const u32& count,
        const blGuardedArray<zamf::EAmmo_Type, 5>& ammo, const blGuardedArray<DPlayer::EPlayerEquip_Type, 5>& slots);
    void ClearEnemy(DEnemy* enemy);
    void Clear();
    void ChangeToFlee();
    void ChangeToCancel();
    int HandleBackKey();
    void OnCancelTouch(blEvent* event);
    void OnButtonTouch(blEvent* event);
    void CleanUpBelt();
    void CloseBelt();
    void SlideHudOut();
    void SlideHudIn();
    void StoreReturn(blEvent* event);
    void ResetTouchQA(blEvent* event);
    void OnTouchQA(blEvent* event);
    void ShadowPlayerAnim(blEvent* event);
    void HideOptions();
    void CloneCharacter(blLevelObject* clone);
    void RefreshClone();
    void HideBubble();
    void OnShowBubble(blEvent* event);
    void OnHideBubble(blEvent* event);
    void DisableQuickTime();
    void OnDamageComplete(blEvent* event);
    void OnDamage();
    void OpenPlate();
    void ClosePlate();
    void OnOpenPlate(blEvent* event);
    void OnClosePlate(blEvent* event);
    void OnRollOut(blEvent* event);
    void OnRollIn(blEvent* event);
    void LoadEfx();
    void UnloadEfx();
    blSceneObject* GetEffect(u32 type);
    void ShowBubble();
    void Megaman(blEvent* event);
    void StartQuickTime();
    void QuickTimeRunTicks(blEvent* event);
    void EndQuickTime(blEvent* event);
    void SetQuickTime(zamf::SQuickAction* action, int offensive);
    void CustomRollOutCallback(blEvent* event);
    void CustomRollInCallback(blEvent* event);
    void RollOut();
    void RollIn();
    void PopulateBeltInfo();
    void OnToggleBelt(blEvent* event);
    void OnTouchBeltButton(blEvent* event);
    void TryBuyHealth(blEvent* event);
    void TryBuyAmmo(blEvent* event);
    // 0019ca68
    void Dummy(blEvent* event) {}

    int m_rolling;                 // 0x18: rolling in or out
    DEnemy* m_pEnemy;              // 0x1c
    u32 m_unknown20;               // 0x20
    u32 m_unknown24;               // 0x24
    int m_beltSize;                // 0x28: 1 four bars, 2 five bars, else three
    blSceneObject* m_pPlate;       // 0x2c: the enemy plate scene
    blSceneObject* m_pSplatter;    // 0x30
    blSceneObject* m_pWeakIcon1;   // 0x34: the first weakness icon
    blSceneObject* m_pWeakIcon2;   // 0x38: the second weakness icon
    blSceneObject* m_pQuickTime;   // 0x3c: the critical button
    blSceneObject* m_pBubble;      // 0x40: the character bubble
    blSceneObject* m_pOptions;     // 0x44: the combat options slid in and out
    u32 m_pad48[2];                // 0x48
    u32 m_ammoItem;                // 0x50: the ammo loot TryBuyAmmo buys
    int m_unknown54;               // 0x54
    blLevelObject* m_pAmmoWeapon;  // 0x58: the weapon the ammo is for
    blSceneObject* m_unknown5C;    // 0x5c
    blSceneObject* m_clones[4];    // 0x60: the first two are locked level objects
    blLevelObject* m_beltWeapons[2]; // 0x70: the weapons the ammo slots (0x68, 0x6c) are for
    blSceneObject* m_pRepairText;  // 0x78
    blSceneObject* m_beltTexts[4]; // 0x7c: the health, energy and two ammo counts
    blSceneObject* m_effects[5];   // 0x8c: normal, poison, electric, fire, frost
    blLevelObject* m_pBubbleClone; // 0xa0: locked
    blSceneObject* m_pBubbleObject; // 0xa4
    u32 m_beltCount;               // 0xa8
    blGuardedArray<blSceneObject*, 5> m_belt; // 0xac
    char* m_labels[5];             // 0xc0: 0x80 each
    char* m_unknownD4[5];          // 0xd4: 0x20 each
    char* m_values[5];             // 0xe8: 0x80 each
    blSceneObject* m_unknownFC[5]; // 0xfc
    char* m_unknown110;            // 0x110: 0x80
    f32 m_quickTime;               // 0x114
    u32 m_attackID;                // 0x118: the quick time attack hash
    int m_rollDirection;           // 0x11c: x sign of the belt roll
    int m_defensive;               // 0x120: a defensive quick time
    int m_luckyQTE;                // 0x124: the next quick time came from luck
    int m_touchQA;                 // 0x128
    int m_beltOpen;                // 0x12c
};

CHECK_OFFSET(EnemyHud, m_pEnemy, 0x1c);
CHECK_OFFSET(EnemyHud, m_belt, 0xac);
CHECK_OFFSET(EnemyHud, m_unknown110, 0x110);
CHECK_OFFSET(EnemyHud, m_beltOpen, 0x12c);
