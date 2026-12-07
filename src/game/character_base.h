// the base character (character_base.cpp): the innermost decorator, holding the stats, look and scene.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "icharacter.h"
#include "bloo/bl_objcomponent.h"

class blLevelObject;
class blSceneObject;
struct SSpawnSaveData;

// the blObjComponent base sits at ARM 0x198 (the decorator component).
class CharacterBase : public ICharacter, public blObjComponent {
public:
    // a character's look: gender, colours and the customization in each slot. ARM size 0x74.
    struct SCustomization {
        u32 unknown0;                          // 0x00
        u32 gender;                            // 0x04: 1 boy, 2 girl
        blGuardedArray<u32, 3> colours;        // 0x08: skin, hair, eyes
        blGuardedArray<u32, 12> customizations; // 0x14: customization ids by slot
        blGuardedArray<u32, 12> slotColours;   // 0x44
    };
    // the saved character: stats and look. ARM size 0xc0.
    struct SData {
        u32 unknown0[3];                     // 0x00
        blGuardedArray<int, 16> attributes;  // 0x0c: by ECharacterAttribute_Type
        SCustomization customization;        // 0x4c
    };

    CharacterBase(blSceneObject* scene, blLevelObject* object);
    ~CharacterBase() override;
    void Init() override;
    void Reset() override;
    void Attack(ICharacter* target) override;
    void React(u32 animation, int strong, u32 damageType) override;
    void TakeHit(u32 damage, u32 type, int critical, f32 scale) override;
    int IsAlive() override;
    void Die() override;
    void ModifyAttribute(ECharacterAttribute_Type type, int delta, int unknown) override;
    int GetAttributeValue(ECharacterAttribute_Type type) override;
    int* GetAttributeValuePtr(ECharacterAttribute_Type type) override;
    void SetAttribute(ECharacterAttribute_Type type, u32 value) override;
    int* GetAttributeTable() override;
    void SetFacing(int facing) override;
    void ChooseIdleAnimation() override;
    void Cleanup() override;

    void OnObjectDestroyed(blEvent* event);
    int HasSpentSkillPoints();
    void ResetStats();
    int CheckRange(blSceneObject* target, int face);
    void IdleAnimationCompleteCallback(blEvent* event);
    void SetSlotColour(u32 slot, u32 colour);
    void SetEyeColour(u32 colour);
    void SetSkinColour(u32 colour);
    void SetHairColour(u32 colour);
    void SetGender(u32 gender);
    void BaseZombieComponents();
    void BaseCharacterComponents();
    void ShowBaseClothing();
    void HideGirlParts();
    void ShowGirlParts();
    void HideBoyParts();
    void ShowBoyParts();
    void SetCustomization(const SCustomization* customization);
    // 0015a5c8
    u32 GetHairColour() { return m_pData->customization.colours[1]; }
    // 0015a5ec
    u32 GetSkinColour() { return m_pData->customization.colours[0]; }
    // 0015a610
    u32 GetEyeColour() { return m_pData->customization.colours[2]; }
    // 0015a634
    u32 GetGender() { return m_pData->customization.gender; }
    // 0015a648
    u32 GetSlotColour(u32 slot) { return m_pData->customization.slotColours[slot]; }
    void OnConflictingSaveData(blEvent* event);
    void SetSpawnData(SSpawnSaveData* data);
    void SetName(const char* name);
    // 0016d258
    SSpawnSaveData* GetSpawnData() { return m_pSpawnData; }
    // 0019c998
    char** GetNamePtr() { return &m_pName; }
    // 000c7a3c
    blSceneObject* GetSceneObject() { return m_pScene; }
    // 00155ea8
    blLevelObject* GetLevelObject() { return m_pLevelObject; }
    // 00155ebc
    SCustomization* GetCustomiztions() { return &m_pData->customization; }
    // 00155ed0
    ICharacter* GetHeadDecorator() { return m_pHeadDecorator; }
    // 0016d244
    void SetHeadDecorator(ICharacter* head) { m_pHeadDecorator = head; }

    SData m_data;                 // 0x1a4: used until a spawn's saved data takes over
    SData* m_pData;               // 0x264
    char m_name[0x20];            // 0x268
    char* m_pName;                // 0x288
    blSceneObject* m_pScene;      // 0x28c
    ICharacter* m_pHeadDecorator; // 0x290
    SSpawnSaveData* m_pSpawnData; // 0x294
    int m_unknown298;             // 0x298
};
