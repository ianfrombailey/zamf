// the player decorator (decorator_player.cpp).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_mutablearray.h"
#include "character_wrapper.h"
#include "inventory.h"
#include "location_manager.h"
#include "item_components.h"
#include "bloo/bl_popup.h"

struct SPlayerSaveData;
class blLevelObject;
class blSceneObject;
class Inventory;
namespace zamf {
struct SAttackType;
}
class Pet;
namespace zamf {
struct SQuickAction;
}

// 0040e514..0040e528: set by the static init (not written yet)
extern u32 kPlayer_StartRunAnimation;
extern u32 kPlayer_LoopRunAnimation;
extern u32 kPlayer_EndRunAnimation;
extern u32 kPlayer_StartTiredRunAnimation;
extern u32 kPlayer_LoopTiredRunAnimation;
extern u32 kPlayer_EndTiredRunAnimation;

namespace zamf {
// a level_table.zcfg row. ARM size 0x1c.
struct SPlayerLevel {
    u32 level;       // 0x00: 1 based
    u32 xp;          // 0x04
    u32 skillPoints; // 0x08: granted on reaching the level
    u32 values[4];   // 0x0c: the gold, cash and energy rewards
};
} // namespace zamf

class DPlayer : public CharacterWrapper {
public:
    // reward kinds (names from AddCurrency's currencies).
    enum EPlayerReward_Type {
        kPlayerRewardEnergy = 0,
        kPlayerRewardCash = 1,
        kPlayerRewardGold = 2,
        kPlayerRewardXP = 3,
        kPlayerRewardItem = 4,
        kPlayerRewardHealth = 6,
        kPlayerRewardUnknown7 = 7,
        kPlayerRewardEvent = 5,
    };
    // equipment slots: 0 and 1 weapons, 2 and 3 equipment.
    enum EPlayerEquip_Type {};
    // a belt item: its ammo type (ammo only), loot id and count in the inventory.
    struct SBasicItemInfo {
        u32 type;   // 0x0
        u32 lootID; // 0x4
        u32 count;  // 0x8
    };

    // the quick action effects of the attack in progress.
    enum EAttackFlags {
        kAttackExtraDamage = 0x1,
        kAttackDouble = 0x2,
        kAttackInstaKill = 0x4,
        kAttackCritical = 0x8,
        kAttackStagger = 0x10,
        kAttackTriple = 0x20,
        kAttackTripleHit = 0x22,
        kAttackDodge = 0x40,
        kAttackBlock = 0x80,
        kAttackReflect = 0x100,
        kAttackBreakShield = 0x200,
        kAttackPenetrate = 0x400,
        kAttackStaggerAlt = 0x800,
    };

    DPlayer(ICharacter* decorated, SPlayerSaveData* save);
    ~DPlayer() override;
    void Reset() override;
    void Attack(ICharacter* target) override;
    void React(u32 type, int value, u32 data) override;
    void TakeHit(u32 attack, u32 damage, int critical, f32 scale) override;
    int IsAlive() override;
    void Die() override;
    void ModifyAttribute(ECharacterAttribute_Type type, int delta, int unknown) override;
    int GetAttributeValue(ECharacterAttribute_Type type) override;
    void SetAttribute(ECharacterAttribute_Type type, u32 value) override;
    int* GetAttributeTable() override;
    void ChooseIdleAnimation() override;

    int SerializeInPlayerLevels();
    int CheckSkillPointCount();
    void CombatShutDownCallBack(blEvent* event);
    void OnAttackPartTwo(blEvent* event);
    void RepeatAttack(blEvent* event);
    void CheckForQAFrame(blEvent* event);
    void ActivateQuickTime();
    void DoubleAttack(ICharacter* target);
    void ExtraDamage(ICharacter* target);
    void InstaKill(ICharacter* target);
    void CriticalAttack(ICharacter* target);
    void Stagger(ICharacter* target);
    void TripleHit(ICharacter* target);
    void TripleAttack(blEvent* event);
    void Reflect(ICharacter* target);
    void Dodge(ICharacter* target);
    void Block(ICharacter* target);
    void BreakShield(ICharacter* target);
    void Penetrate(ICharacter* target);
    void StaggerAlt(ICharacter* target);
    int CheckRange(blSceneObject* target, int face);
    int RunToTarget(blSceneObject* target);
    static void UpdateWeaponText();
    void ShowWeapon(EPlayerEquip_Type slot);
    int ReloadWeapon(EPlayerEquip_Type slot);
    int ReloadWeapon(blLevelObject* weapon);
    void ClearCombat();
    int PrepareAttack(ICharacter* target, zamf::SAttackType attack, EPlayerEquip_Type equip);
    void OnReadyToAttack(blEvent* event);
    void Revive();
    int IsEquipped(blLevelObject* object);
    void HandleDiedCallback(blEvent* event);
    bool HasWeaponEquipped();
    void AdvancePlayerLevel(int dropRewards);
    void SetPlayerLevel(u32 level);
    void AddXP(int xp);
    void OnLevelUpAnimComplete(blEvent* event);
    void LevelupPopup(int force);
    void AcceptedLevelUpDialog(blEvent* event);
    int Spend(u32 type, u32 amount);
    void EnergyTutorialCallback(blEvent* event);
    int CanSpend(u32 type, u32 amount);
    static u32* temp_GetGoldPtr();
    int Reward(EPlayerReward_Type type, u32 amount, blSceneObject* source);
    u32 GetExpendableValue(u32 type);
    void SetEquipmentSlotCosts(blGuardedArray<zamf::SSlotCost, 2>* costs);
    zamf::SSlotCost GetEquipmentSlotCosts(u32 slot);
    // 00187e10
    Inventory* GetInventory() { return m_pInventory; }
    // each refills m_basicItems and returns it.
    blMutableArray<SBasicItemInfo>& GetHealthItems();
    blMutableArray<SBasicItemInfo>& GetEnergyItems();
    blMutableArray<SBasicItemInfo>& GetAmmoItems();
    void RecalculateBonuses();
    void HandleDamageEquipment(blEvent* event);
    int EquipRequirements(blLevelObject* item);
    int UseItem(blLevelObject* item);
    void EquipItem(blLevelObject* item, u32 slot);
    void ShowCustomizationForEquipment(blLevelObject* item);
    void HideCustomizationForEquipment(blLevelObject* item);
    int FindAvailableSlotForItem(blLevelObject* item, u32 slot);
    int FindEquippedSlotForItem(blLevelObject* item);
    void UnEquipItem(blLevelObject* item, u32 slot);
    blLevelObject* GetEquippedWeapon(u32 slot);
    blLevelObject* GetEquippedItem(EPlayerEquip_Type slot);
    void UnlockEquipmentSlot(u32 slot);
    int IsEquipmentSlotUnlocked(u32 slot);
    void ShowEquipmentSlot(u32 slot);
    int CanDoAttack(u32 attack, EPlayerEquip_Type equip, int& reason);
    void UnEquipCallback(blEvent* event);
    void TryRepairPurchase(blEvent* event);
    int HasAmmoOfType(zamf::EAmmo_Type type);
    void GetCombatOptions(u32* attacks, zamf::EAmmo_Type* ammo, EPlayerEquip_Type* equip);
    // 0018b8e0
    u32 GetEnergyRegenRate() { return m_energyRegenRate; }
    void SetEneryRegenRate(u32 rate);
    void OnEnergyRegen(blEvent* event);
    void SetRegenTimesAfterClear(u32 first, u32 second);
    void SetHealthRegenRate(u32 rate);
    void OnHealthRegen(blEvent* event);
    void ValidateTimers();
    void SetSaveData(SPlayerSaveData* save);
    void CheckNewSkillPoints();
    // 0018cacc: the name is the save's first field.
    const char* GetName() { return (const char*)m_pSaveData; }
    static const char* GetTeam();
    void SetName(const char* name);
    void GenerateUUID();
    const char* GetUUID();
    f32 GetAttributeValueF(ECharacterAttribute_Type type, int bonusOnly);
    u32 GetNumSkillPoints();
    void SetSkillPoints(u32 points);
    void AddSkillPoints(u32 points);
    u32 ResetSkillPoints();
    int HasSpentSkillPoints();
    void AddEnemyKilled();
    void AddItemUsed();
    u32 GetTotalEnemiesKilled();
    u32 GetTotalItemsUsed();
    void SwapPet();
    int AddPet(u32 id);
    void RemovePet(u32 id);
    int HasMadeDecentPurchase();
    void EmptyPlayerInventory();
    // 0018de30
    Pet* GetActivePet() { return m_pActivePet; }
    void OnPlayerExpression(blEvent* event);
    void OnLevelupSkillPoints(blEvent* event);
    void OnSkillPointReset(blEvent* event);
    void OnMenuConfirm(blEvent* event);
    void OnClose(blEvent* event);
    void OnUnlockWeaponSlot(blEvent* event);
    int AssignSkillPoints(u32 attribute);
    int IsOnATeam();
    const char** temp_GetNamePtr();
    u32 GetSpentSkillPoints();
    u32 GetSkillResetCost();
    blSceneObject* GetSceneObject();
    // 0014e03c
    SPlayerSaveData* GetSaveData() { return m_pSaveData; }
    blLevelObject* GetLevelObject();
    blLevelObject* GetShownWeapon();
    u32 GetShownWeaponID();
    blSceneObject* GetOffhandWeapon();
    // 002e3898
    void SetTarget(class DEnemy* target) { m_pTarget = target; }
    // 001aaed0
    u32 GetPlayerLevel() { return m_playerLevel; }
    // 001aae9c
    void SetMaxSkill(u32 skill) { m_maxSkill = skill; }
    // 0025fbac
    u32 GetMaxSkill() { return m_maxSkill; }
    // 001aae88
    void SetSkillBaseResetCost(u32 cost) { m_skillBaseResetCost = cost; }

    int m_attack;                     // 0x19c: the attack id in progress, 0x1000 for none
    zamf::SQuickAction* m_pQuickAction; // 0x1a0: the quick time of the attack in progress
    u32 m_unknown1A4;                 // 0x1a4
    u32 m_attackFlags;                // 0x1a8: EAttackFlags of the attack in progress
    u32 m_unknown1AC;                 // 0x1ac
    u32 m_playerLevel;                // 0x1b0
    u32 m_numLevels;                  // 0x1b4
    u32 m_pendingXP;                  // 0x1b8: xp past a level up, added after its dialog
    const char* m_pName;              // 0x1bc: for temp_GetNamePtr
    blSceneObject* m_pExpressionIcon; // 0x1c0
    blLevelObject* m_pShownWeapon;    // 0x1c4
    blSceneObject* m_offhandWeapons[2]; // 0x1c8: the offhand scene of weapon slot 0 and 1
    blGuardedArray<blLevelObject*, 4> m_weaponSlots; // 0x1d0: by EPlayerEquip_Type
    Inventory* m_pInventory;          // 0x1e0
    u32 m_unknown1E4;                 // 0x1e4
    u32 m_unknown1E8;                 // 0x1e8
    f32 m_unknown1EC;                 // 0x1ec
    SPlayerSaveData* m_pSaveData;     // 0x1f0
    u32 m_energyRegenRate;            // 0x1f4: seconds
    u32 m_healthRegenRate;            // 0x1f8: seconds
    blMutableArray<zamf::SPlayerLevel>* m_pLevels; // 0x1fc
    blGuardedArray<zamf::SSlotCost, 2> m_slotCosts; // 0x200
    blSceneObject* m_pLevelText;      // 0x210
    blSceneObject* m_pLevelTextShadow; // 0x214
    class DEnemy* m_pTarget;          // 0x218
    Pet* m_pActivePet;                // 0x21c
    blPopup::LevelUpInformation m_skillPopup; // 0x220: what the skill point popup shows
    u32 m_skillBaseResetCost;         // 0x240
    u32 m_maxSkill;                   // 0x244
    u32 m_newSkillPoints;             // 0x248: skill points came with the last level
    u32 m_skillPointsPending;         // 0x24c: points to announce once back in gameplay
    u32 m_skillsAssigned;             // 0x250: a point was spent since the level up refill
    blMutableArray<SBasicItemInfo> m_basicItems; // 0x254
    u32 m_unknown260;                 // 0x260
    u32 m_unknown264;                 // 0x264: the fixed damage while 0x260 is set
    zamf::SAttackType m_currentAttack; // 0x268: unknown18 (0x280) is the attack animation, its end the next id
};

void L_GenerateOffhandString(char* name);

// the player's run animation distances (run 33: declared for the main menu).
extern const int kPlayer_StartRunAnimationDist; // 003988b8
extern const int kPlayer_LoopRunAnimationDist;  // 003988bc
extern const int kPlayer_EndRunAnimationDist;   // 003988c0
