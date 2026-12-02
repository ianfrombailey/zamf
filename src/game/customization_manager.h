// the customization manager (customization_manager.cpp).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_listmanager.h"
#include "bl_mutablearray.h"
#include "bl_stringtable.h"
#include "bl_hashtable.h"
#include "bloo/bl_singleton.h"
#include "character_base.h"

class blEvent;
class blSceneObject;
struct blStaticBuffer;
struct blTextureAtlas;
class CharacterBase;

// 00161da4: release builds keep no hash names.
const char* Unhash(u32 hash);

class CustomizationManager : public blSingleton<CustomizationManager> {
public:
    // a part of a customization: its sprite resource. ARM size 0xc.
    struct SCustomizationPart {
        const char* resource; // 0x0: a string table offset until remapped
        u32 unknown4;         // 0x4
        u32 remapped;         // 0x8: the resource was remapped
    };
    // what a part's resource name says: "<sprite>_<node>_<gender>_<colouring>.png". ARM size 0x18.
    struct SPartInfo {
        u32 sprite;               // 0x00
        u32 node;                 // 0x04
        u32 gender;               // 0x08: 0 either, 1 boy, 2 girl
        u32 colouring;            // 0x0c: 0 none (x), 1 hair, 2 skin, 3 slot colour (cm)
        u32 colour;               // 0x10
        const char* resource;     // 0x14
    };
    // a customizations.zfco record (names partly invented). ARM size 0x54.
    struct SCustomization {
        u32 id;        // 0x00
        u32 tag;       // 0x04: rewards unlock every customization with the tag
        u32 list;      // 0x08: "storeicons" for the store icon versions
        u32 slot;      // 0x0c: also the card animation
        u32 part;      // 0x10: the part tag customized into the slot
        u32 gender;    // 0x14: "boy" or "girl"
        const char* name; // 0x18
        u32 unknown1C; // 0x1c
        u32 unknown20; // 0x20
        u32 unknown24; // 0x24
        u32 unknown28; // 0x28
        u32 colour;    // 0x2c
        u32 unknown30; // 0x30
        u32 premium;   // 0x34: only the player may wear it
        u32 bonus38;   // 0x38
        u32 bonus3C;   // 0x3c
        u32 bonus40;   // 0x40
        u32 bonus44;   // 0x44
        u32 partCount; // 0x48
        SCustomizationPart* parts; // 0x4c
        SCustomization* pBase; // 0x50: the store icon version (set at load)
    };
    // a part loaded onto a character.
    struct SActiveCustomizationPart {
        u32 slot;                       // 0x00
        CharacterBase* pCharacter;      // 0x04
        blSceneObject* pObject;         // 0x08
        SCustomization* pShown;         // 0x0c
        SCustomizationPart* pPart;      // 0x10
    };
    // a character's loaded parts.
    struct CustomizationPartList {
        u32 count;                                            // 0x00
        blGuardedArray<SActiveCustomizationPart, 48> parts;   // 0x04
    };

    // the filtered customization list AppendToCustomizationList builds.
    struct SCustomizationList {
        u32 count;                                  // 0x000
        blGuardedArray<SCustomization*, 300> items; // 0x004
    };

    CustomizationManager();
    ~CustomizationManager();
    void Init();
    int SerializeInCharacterConfigurations();
    int SerializeInCustomizations();
    void MapToStoreIconCustomization(SCustomization* customization);
    CharacterBase::SCustomization* GetCharacterCustomizations(u32 type);
    void RecycleCharacter(blEvent* event);
    u32 Customize(CharacterBase* character);
    u32 GetResourceTag(const char* resource);
    int Customize(CharacterBase* character, u32 slot, u32 part, u32 colour, u32 id);
    void UnloadCustomization(CharacterBase* character, blSceneObject* object);
    static void ClearCustomizationAtlas();
    void ReloadCustomizations();
    void GetResourceForPart(SCustomizationPart* part, char* dst, u32 size);
    SPartInfo GetPartInfo(SCustomizationPart* part);
    int IsPartForCharacter(CharacterBase* character, SCustomizationPart* part, u32 unknown);
    void RemoveActiveCustomization(CharacterBase* character, u32 slot, SCustomization* customization);
    int HasCustomization(CharacterBase* character, SCustomization* customization);
    int HasCustomization(CharacterBase* character, u32 slot, u32 part);
    int HasActiveCustomizations(CharacterBase* character);
    int ClearCustomizationsForCharacter(CharacterBase* character, CustomizationPartList* parts);
    int LoadCustomizationPartIntoAtlas(SCustomizationPart* part, blTextureAtlas* atlas, int reload);
    blSceneObject* LoadCustomizationPartEx(SCustomizationPart* part, u32 atlas, int reload);
    void LoadCustomizationPartEx_NoScene(SCustomizationPart* part, u32 atlas);
    int LoadCustomization(CharacterBase* character, blSceneObject* object, blTextureAtlas* atlas,
        SCustomization* customization, SCustomizationPart* part, u32 unknown, u32 slot,
        blStaticBuffer* buffer1, blStaticBuffer* buffer2);
    void UpdateCustomizations(CharacterBase* character, u32 slot, u32 id);
    int CustomizeSlot(CharacterBase* character, u32 index, u32 id);
    u32 GetCustomizationColour(u32 kind, u32 index);
    u32 GetNumberCustomizationColours(u32 kind);
    void HidePartsForSlot(blSceneObject* object, u32 slot, int zombie);
    void ShowPartsForSlot(blSceneObject* object, u32 slot, u32 node, u32 unknown, int zombie);
    void ResetCharacter(CharacterBase* character);
    void ResetCustomizations(CharacterBase* character);
    const char* GetRandomItemForCharacter(CharacterBase* character, u32 slot);
    u32 RandomPurchasedCustomizationForSlot(CharacterBase* character, u32 slot);
    void RandomizeSlot(CharacterBase* character, u32 slot);
    void RandomizeBase(CharacterBase* character);
    SCustomization* GetCustomization(u32 slot, u32 part, u32 gender, u32 list, u32 skip, u32 id);
    u32 GetReplacementNodeForPart(u32 slot, const SCustomizationPart* part);
    u32 GetNumPartsForCustomization(u32 slot, u32 part, u32 gender);
    SCustomizationPart* GetCustomizationParts(u32 slot, u32 part, u32 gender);
    const char* GetSlotNameFromIndex(u32 index);
    u32 GetSlotIndexFromName(u32 name);
    void ListnameForRandomization(char* dst, u32 size, CharacterBase* character, u32 slot);
    void ListnameForComponents(char* dst, u32 size, CharacterBase* character, u32 slot);
    u32 GetNumCustomizations(CharacterBase* character, u32 slot);
    u32 GetNumCustomizationVariations(CharacterBase* character, u32 slot, u32 part);
    CustomizationPartList* GetActiveCustomizations(CharacterBase* character);
    int FilterItemFromList(SCustomization* customization, u32 filter);
    SCustomizationList* AppendToCustomizationList(CharacterBase* character, u32 slot, u32 filter);
    void ResetCustomizationList();
    void RecolourExistingCustomization(CharacterBase* character, u32 slot, u32 colour, u32 kind);
    void ColourPart(blSceneObject* object, SPartInfo& info, CharacterBase* character, u32 slot);
    void ColourZombiePart(blSceneObject* object, CharacterBase* character, u32 slot, u32 colour);
    bool IsOnlyOneCharacterCustomized();
    bool IsCharacterCustomization(SCustomization* customization);
    static bool MarkCustomizationPurchasedByID(u32 id);
    int IsCustomizationPremiumByName(u32 name);
    int IsCustomizationPremiumByID(u32 id);
    static int IsCustomizationPurchasedByID(u32 id);
    int CustomizationMatchesGender(SCustomization* customization, u32 gender);
    int MarkCustomizationsNewByLevel(CharacterBase* character, u32 level);
    static bool MarkCustomizationNewByID(u32 id);
    static int IsCustomizationNewByID(u32 id);
    static int ClearCustomizationNewByID(u32 id);
    static int MarkCustomizationUnpurchasedByID(u32 id);
    static void MarkAllCustomizationsUnpurchased();
    void MarkAllNonPremiumCustomizationsAsPurchased();
    SCustomization* GetCustomizationByID(u32 id);
    int IsValid(const CharacterBase::SCustomization* customization);
    void Reset();
    u32 GenerateIdentifierForCustomization(const char* a, const char* b, const char* c, const char* d,
        const char* e);
    SCustomization* GetFirstDefaultCustomizationForSlot(CharacterBase* character, u32 slot);
    void OnPartDestroyed(blEvent* event);
    u32 FindCustomizationIDByTag(u32 tag);
    int FindAllCustomizationsByTag(u32 tag, void (CustomizationManager::*action)(SCustomization*));
    void UnlockWithTag(SCustomization* customization);
    void UnlockAll();
    void RewardCustomization(u32 id);
    SCustomization* FindOppositeGenderVersion(SCustomization* customization);

    blListManager m_generatedLists;          // 0x00: customization_lists_generated.blls
    blListManager m_lists;                   // 0x28: customization_lists.blls
    blStringTable m_strings;                 // 0x50
    SCustomization* m_pCustomizations;       // 0x64
    SCustomizationPart* m_pParts;            // 0x68
    CharacterBase::SCustomization* m_pConfigurations; // 0x6c
    u32 m_numConfigurations;                 // 0x70
    u32 m_unknown74;                         // 0x74
    u32 m_numCustomizations;                 // 0x78
    u32 m_numParts;                          // 0x7c
    blHashTable<CustomizationPartList, 4>* m_pActive; // 0x80: by character
    SCustomizationList m_list;               // 0x84
};
