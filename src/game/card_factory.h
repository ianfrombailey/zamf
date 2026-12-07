// the item card factory (jni/src/card_factory.h): builds the item cards shown by the inventory, workshop,
// customization and event screens. a class template of static functions; each state that shows cards has its
// own copy, T being the class that gets the card's button callbacks.
#pragma once

#include "bl.h"
#include "bl_colour.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"
#include "bloo/bl_stringmanager.h"

#include "character_base.h"
#include "customization_manager.h"
#include "global.h"
#include "inventory.h"
#include "item_components.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "zamf_utilities.h"

class blEvent;




template <typename T>
class CardFactory {
public:
    typedef void (T::*Callback)(blEvent* event);

    // the card features (SItemCard::features bits).
    enum EFeature {
        kFeature_StatFields = 0x2,
        kFeature_Ammunition = 0x4,
        kFeature_StackCounter = 0x8,
        kFeature_ItemCost = 0x10,
        kFeature_SpriteReplacement = 0x20,
        kFeature_DurabilityIcon = 0x40,
        kFeature_ItemLevel = 0x80,
        kFeature_Flippable = 0x100,
        kFeature_BuffIcons = 0x200,
        kFeature_Trashable = 0x400,
        kFeature_NewIndicator = 0x800,
        kFeature_TextDescription = 0x1000,
        kFeature_BuySellUseButton = 0x2000,
        kFeature_Customization = 0x4000,
        kFeature_RepairCost = 0x8000,
        kFeature_EmptySlotLock = 0x10000,
        kFeature_InfiniteStack = 0x20000,
        kFeature_UnlockPlayerSlot = 0x40000,
        kFeature_AmmoItemCost = 0x80000,
        kFeature_DamageType = 0x100000,
    };

    // the item values read from the level object's components. ARM size 0x5c. names invented.
    struct SItemData {
        u32 isWeapon;       // 0x10
        u32 isStackable;    // 0x14: an item with a stack size
        u32 isItem;         // 0x18
        u32 isEquipment;    // 0x1c
        u32 equipment04;    // 0x20
        u32 equipment08;    // 0x24
        u32 equipment14;    // 0x28
        u32 item08;         // 0x2c
        const char* description; // 0x30: the goods text
        u32 goods0C;        // 0x34
        u32 goods14;        // 0x38
        u32 goods10;        // 0x3c
        u32 goods18;        // 0x40
        f32 bonuses[4];     // 0x44: bonus values 1, 2, 5, 4
        u32 ammoType;       // 0x54: weapon 08 or item 00
        u32 current;        // 0x58: ammo or stack size in the inventory
        u32 maximum;        // 0x5c: weapon 0c or item 08
        u32 weapon00;       // 0x60
        u32 weapon14;       // 0x64
        u32 unknown68;      // 0x68: set by the inventory CreateCard
    };

    // one card. ARM size 0xc4.
    struct SItemCard {
        blSceneObject* pCard;           // 0x00
        blSceneObject* pSprite;         // 0x04: the item sprite
        u32 features;                   // 0x08: EFeature bits
        u32 state;                      // 0x0c
        SItemData item;                 // 0x10: cleared before the attributes are read
        f32 fade;                       // 0x6c
        u32 metatype;                   // 0x70
        T* pListener;                   // 0x74
        blSceneObject* buffIcons[4];    // 0x78
        blSceneObject* pAmmoBar;        // 0x88
        blSceneObject* pAmmoIcon;       // 0x8c
        blSceneObject* pDurabilityBar;  // 0x90
        blSceneObject* pDamageIcon;     // 0x94: names invented
        blSceneObject* pDamageIcon2;    // 0x98
        blSceneObject* pDamageOverlay;  // 0x9c
        Callback onPress;               // 0xa0
        Callback onFlip;                // 0xa8
        Callback onTrash;               // 0xb0
        CustomizationManager::SCustomization* pCustomization; // 0xb8
        blLevelObject* pObject;         // 0xbc
        int unknownC0;                  // 0xc0
    };

    static const char* kCardAnimations[18];
    static u32 kCardColour_AmmoBar;
    static u32 kCardColour_AmmoBar_Back;
    static u32 kCardColour_GreenDurabilityText;
    static u32 kCardColour_GreenDurabilityBar_Back;
    static u32 kCardColour_GreenDurabilityBar_Front;
    static u32 kCardColour_YellowDurabilityText;
    static u32 kCardColour_YellowDurabilityBar_Back;
    static u32 kCardColour_YellowDurabilityBar_Front;
    static u32 kCardColour_RedDurabilityText;
    static u32 kCardColour_RedDurabilityBar_Back;

    static SItemCard CreateCard(const char* name, blLevelObject* object, int unknown,
                                CustomizationManager::SCustomization* customization, u32 features, T* listener,
                                Callback onPress, Callback onFlip, Callback onTrash);
    static SItemCard CreateCard(const char* name, blLevelObject* object, Inventory* inventory, int unknown,
                                u32 features, T* listener, Callback onPress, Callback onFlip, Callback onTrash,
                                u32 unknown68);
    static void BaseCard(SItemCard* card);
    static void SetCardFeatures(SItemCard* card, u32 features);
    static void PopulateCustomizationData(SItemCard* card, CustomizationManager::SCustomization* customization);
    static void PopulateItemData(SItemCard* card, Inventory* inventory);
    static void Create(SItemCard* card);
    static void ProcessAttribsData(SItemCard* card, blLevelObject* object, Inventory* inventory);
    static bool TestFeature(SItemCard* card, u32 feature);
    static void FadeCard(SItemCard* card, u32 colour, f32 fade);

    static void NormalState(SItemCard* card);
    static void DisabledState(SItemCard* card);
    static void EmptyState(SItemCard* card);

    static void HighlightCard(blSceneObject* card, u32 colour, u32 slot);
    static void UnhighlightCard(blSceneObject* card);
    static void CreateFeature_Customization(SItemCard* card, CustomizationManager::SCustomization* customization);
    static void CreateFeature_SpriteReplacement(SItemCard* card, blSceneObject* sprite);
    static void CreateFeature_Flippable(SItemCard* card);
    static void CreateFeature_Ammunition(SItemCard* card, u32 ammoType, u32 current, u32 maximum);
    static void CreateFeature_DurabilityIcon(SItemCard* card, u32 current, u32 maximum);
    static void CreateFeature_BuffIcons(SItemCard* card, u32 health, u32 attack, u32 energy, u32 luck);
    static void CreateFeature_StatFields(SItemCard* card, u32 health, u32 attack, u32 energy, u32 luck, u32 unused);
    static void CreateFeature_ItemCost(SItemCard* card, u32 gold, u32 cash);
    static void CreateFeature_RepairCost(SItemCard* card, u32 percent, u32 cost);
    static void CreateFeature_AmmoItemCost(SItemCard* card, u32 gold, u32 cash);
    static void CreateFeature_DamageType(SItemCard* card, u32 type);
    static void CreateFeature_StackCounter(SItemCard* card, u32 current, u32 maximum);
    static void CreateFeature_EmptySlotLock(SItemCard* card, const zamf::SSlotCost& cost);
    static void CreateFeature_UnlockPlayerSlot(SItemCard* card, DPlayer* player, u32 slot);
    static void CreateFeature_Trashable(SItemCard* card);
    static void CreateFeature_ItemLevel(SItemCard* card, u32 level);
    static void CreateFeature_TextDescription(SItemCard* card, const char* text);
    static void CreateFeature_BuySellUseButton(SItemCard* card);
    static void CreateFeature_NewIndicator(SItemCard* card);

    static void HideFeature_Customization(SItemCard* card);
    static void HideFeature_SpriteReplacement(SItemCard* card);
    static void HideFeature_Flippable(SItemCard* card);
    static void HideFeature_Ammunition(SItemCard* card);
    static void HideFeature_Trashable(SItemCard* card);
    static void HideFeature_DurabilityIcon(SItemCard* card);
    static void HideFeature_ItemLevel(SItemCard* card);
    static void HideFeature_BuffIcons(SItemCard* card);
    static void HideFeature_TextDescription(SItemCard* card);
    static void HideFeature_StatFields(SItemCard* card);
    static void HideFeature_ItemCost(SItemCard* card);
    static void HideFeature_StackCounter(SItemCard* card);
    static void HideFeature_DamageType(SItemCard* card);
    static void HideFeature_BuySellUseButton(SItemCard* card);
    static void HideFeature_NewIndicator(SItemCard* card);
    static void HideFeature_EmptySlotLock(SItemCard* card);
    static void HideFeature_UnlockPlayerSlot(SItemCard* card);

    static void SwitchMode(SItemCard* card, u32 mode);
    static void DestroyCard(SItemCard* card);
    static void UpdateFeature(SItemCard* card, u32 feature);
    static void LockedState(SItemCard* card);
    static void BrokenState(SItemCard* card);
    static void EventRewardState(SItemCard* card);
    static void DeactivateState(SItemCard* card);
    static void UpdateCust(SItemCard* card, CustomizationManager::SCustomization* customization);
};

// 003fea10 (InventoryState copy)
template <typename T>
const char* CardFactory<T>::kCardAnimations[18] = {
    "ambient", "accessory_back", "accessory_belt", "accessory_body", "accessory_head", "body",
    "head", "feet", "hair", "hands", "legs", "mouth",
    "nose", "weapons", "ammo", "card_back", "blank_item_slot", "deactivated_item",
};

// the card colours, set in each object's static init (00410fd0.. in zf_eventmanager).
template <typename T>
u32 CardFactory<T>::kCardColour_AmmoBar = BlColour_FromHexString("2AB2FF");
template <typename T>
u32 CardFactory<T>::kCardColour_AmmoBar_Back = BlColour_FromHexString("1C709F");
template <typename T>
u32 CardFactory<T>::kCardColour_GreenDurabilityText = BlColour_FromHexString("75E03F");
template <typename T>
u32 CardFactory<T>::kCardColour_GreenDurabilityBar_Back = BlColour_FromHexString("3E8B19");
template <typename T>
u32 CardFactory<T>::kCardColour_GreenDurabilityBar_Front = BlColour_FromHexString("5AE018");
template <typename T>
u32 CardFactory<T>::kCardColour_YellowDurabilityText = BlColour_FromHexString("FFA622");
template <typename T>
u32 CardFactory<T>::kCardColour_YellowDurabilityBar_Back = BlColour_FromHexString("8F4B2B");
template <typename T>
u32 CardFactory<T>::kCardColour_YellowDurabilityBar_Front = BlColour_FromHexString("FFAE00");
template <typename T>
u32 CardFactory<T>::kCardColour_RedDurabilityText = BlColour_FromHexString("FF5F5F");
template <typename T>
u32 CardFactory<T>::kCardColour_RedDurabilityBar_Back = BlColour_FromHexString("6B2750");

// 0024d08c
template <typename T>
void CardFactory<T>::SetCardFeatures(SItemCard* card, u32 features)
{
    card->features = features;
}

// 0024d7a8
template <typename T>
void CardFactory<T>::PopulateItemData(SItemCard* card, Inventory* inventory)
{
    blLevelObject* object = card->pObject;
    if (object != nullptr) {
        BlMemZero(&card->item, sizeof(card->item));
        ProcessAttribsData(card, object, inventory);
    }
}

// 0024fc44
template <typename T>
void CardFactory<T>::ProcessAttribsData(SItemCard* card, blLevelObject* object, Inventory* inventory)
{
    if (object == nullptr)
        return;
    GoodsComponent* goods = static_cast<GoodsComponent*>(object->GetComponent(kGoodsComponent_Name));
    WeaponComponent* weapon = static_cast<WeaponComponent*>(object->GetComponent(kWeaponComponent_Name));
    EquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(object->GetComponent(kEquipmentComponent_Name));
    ItemComponent* item = static_cast<ItemComponent*>(object->GetComponent(kItemComponent_Name));
    BonusesComponent* bonuses = static_cast<BonusesComponent*>(object->GetComponent(kBonusesComponent_Name));
    zamf::SWeaponsComponent* weaponAttribs = weapon != nullptr ? weapon->GetAttributes() : nullptr;
    zamf::SGoodsComponent* goodsAttribs = goods != nullptr ? goods->GetAttributes() : nullptr;
    zamf::SItemComponent* itemAttribs = item != nullptr ? item->GetAttributes() : nullptr;
    zamf::SEquipmentComponent* equipmentAttribs = equipment != nullptr ? equipment->GetAttributes() : nullptr;
    zamf::SBonusComponent* bonusAttribs = bonuses != nullptr ? bonuses->GetAttributes() : nullptr;

    card->item.isWeapon = object->GetMetatype() == kMetatype_Weapon && weapon != nullptr ? 1 : 0;
    // the original reads the item attributes without a null check
    card->item.isStackable =
        object->GetMetatype() == kMetatype_Item && card->item.isWeapon == 0 && itemAttribs->unknown00 != 0 ? 1 : 0;
    card->item.isItem = object->GetMetatype() == kMetatype_Item && card->item.isStackable == 0 ? 1 : 0;
    card->item.isEquipment = object->GetMetatype() == kMetatype_Equipment;
    if (equipmentAttribs != nullptr) {
        card->item.equipment04 = static_cast<u32>(equipmentAttribs->unknown04);
        card->item.equipment08 = static_cast<u32>(equipmentAttribs->unknown08);
        card->item.equipment14 = equipmentAttribs->unknown14;
    }
    if (bonusAttribs != nullptr) {
        if (bonusAttribs->type != 0) {
            BlMemCpy(&card->item.bonuses[0], &bonusAttribs->values[0], 4);
            BlMemCpy(&card->item.bonuses[1], &bonusAttribs->values[1], 4);
            BlMemCpy(&card->item.bonuses[2], &bonusAttribs->values[4], 4);
            BlMemCpy(&card->item.bonuses[3], &bonusAttribs->values[3], 4);
        } else {
            card->item.bonuses[0] = static_cast<f32>(static_cast<int>(bonusAttribs->values[0]));
            card->item.bonuses[1] = static_cast<f32>(static_cast<int>(bonusAttribs->values[1]));
            card->item.bonuses[2] = static_cast<f32>(static_cast<int>(bonusAttribs->values[4]));
            card->item.bonuses[3] = static_cast<f32>(static_cast<int>(bonusAttribs->values[3]));
        }
    }
    if (goodsAttribs != nullptr) {
        card->item.goods0C = goodsAttribs->unknown0C;
        card->item.goods14 = goodsAttribs->unknown14;
        card->item.goods10 = goodsAttribs->unknown10;
        card->item.goods18 = goodsAttribs->unknown18;
        card->item.description = goodsAttribs->description;
    }
    if (inventory != nullptr) {
        if (weaponAttribs != nullptr) {
            card->item.ammoType = weaponAttribs->unknown08;
            card->item.maximum = weaponAttribs->unknown0C;
            card->item.current = inventory->GetCurrentAmmoForWeapon(card->pObject);
            card->item.weapon00 = weaponAttribs->unknown00;
            card->item.weapon14 = weaponAttribs->unknown14;
        }
        if (itemAttribs != nullptr) {
            card->item.item08 = itemAttribs->unknown08;
            if (card->item.ammoType == 0) {
                card->item.ammoType = itemAttribs->unknown00;
                card->item.maximum = itemAttribs->unknown08;
                card->item.current = inventory->GetCurrentStackSizeForItem(card->pObject);
            }
        }
    }
}

// 0024d7e4
template <typename T>
void CardFactory<T>::NormalState(SItemCard* card)
{
}

// 0024e05c
template <typename T>
void CardFactory<T>::DisabledState(SItemCard* card)
{
    FadeCard(card, 0xffffffff, 0.4f);
}

// 0024e07c
template <typename T>
void CardFactory<T>::EmptyState(SItemCard* card)
{
    card->pCard->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash(kCardAnimations[16]), 0);
}

// 0024efc4
template <typename T>
void CardFactory<T>::HideFeature_SpriteReplacement(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("default_item_marker"));
}

// 0024efec
template <typename T>
void CardFactory<T>::HideFeature_Flippable(SItemCard* card)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->RemoveButton(card->pCard, BlHash("more_info_btn"));
    effects->RemoveButton(card->pCard, BlHash("back_btn"));
    card->pCard->HideBl2DSprite(BlHash("more_info_btn"));
    card->pCard->HideBl2DSprite(BlHash("back_btn"));
    card->pCard->HideBl2DSprite(BlHash("more_info_down"));
    card->pCard->HideBl2DSprite(BlHash("back_btn_down"));
}

// 0024f0b0
template <typename T>
void CardFactory<T>::HideFeature_Ammunition(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("ammunition_amount_marker"));
}

// 0024f0d8
template <typename T>
void CardFactory<T>::HideFeature_Trashable(SItemCard* card)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->RemoveButton(card->pCard, BlHash("trash_btn"));
    card->pCard->HideBl2DSprite(BlHash("trash_btn"));
    card->pCard->HideBl2DSprite(BlHash("trash_btn_down"));
}

// 0024f144
template <typename T>
void CardFactory<T>::HideFeature_DurabilityIcon(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("durability_amount_marker"));
    card->pCard->HideBl2DSprite(BlHash("green_durability"));
    card->pCard->HideBl2DSprite(BlHash("red_durability"));
    card->pCard->HideBl2DSprite(BlHash("broken_front"));
    card->pCard->HideBl2DSprite(BlHash("yellow_durability"));
    card->pCard->HideBl2DSprite(BlHash("yellow_durability_front"));
}

// 0024f1f8
template <typename T>
void CardFactory<T>::HideFeature_ItemLevel(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("level_text"));
}

// 0024f220
template <typename T>
void CardFactory<T>::HideFeature_BuffIcons(SItemCard* card)
{
    char name[32];
    for (u32 i = 0; i < 4; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "buff_%u_marker", i + 1);
        card->pCard->HideBl2DSprite(BlHash(name));
    }
}

// 0024f2ac
template <typename T>
void CardFactory<T>::HideFeature_TextDescription(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("text_description"));
}

// 0024f85c
template <typename T>
void CardFactory<T>::HideFeature_ItemCost(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("gold_lip"));
    card->pCard->HideBl2DSprite(BlHash("cash_lip"));
    card->pCard->HideBl2DSprite(BlHash("gold_amount_text_left"));
    card->pCard->HideBl2DSprite(BlHash("gold_skull_left"));
    card->pCard->HideBl2DSprite(BlHash("cash_amount_text_right"));
    card->pCard->HideBl2DSprite(BlHash("cash_right"));
    card->pCard->HideBl2DSprite(BlHash("gold_amount_text_centre"));
    card->pCard->HideBl2DSprite(BlHash("gold_skull_centre"));
    card->pCard->HideBl2DSprite(BlHash("cash_amount_text_centre"));
    card->pCard->HideBl2DSprite(BlHash("cash_centre"));
}

// 0024f980
template <typename T>
void CardFactory<T>::HideFeature_StackCounter(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("ammo_amount_bg"));
    card->pCard->HideBl2DSprite(BlHash("ammo_amount_text"));
    card->pCard->HideBl2DSprite(BlHash("ammo_total_text"));
}

// 0024f9e0
template <typename T>
void CardFactory<T>::HideFeature_DamageType(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("damage_type_marker"));
    card->pCard->HideBl2DSprite(BlHash("damage_type_overlay"));
    card->pCard->HideBl2DSprite(BlHash("damage_type_marker2"));
}

// 0024fa40
template <typename T>
void CardFactory<T>::HideFeature_BuySellUseButton(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("buy_sell_btn_marker"));
}

// 0024fa68
template <typename T>
void CardFactory<T>::HideFeature_Customization(SItemCard* card)
{
}

// 0024fa70
template <typename T>
void CardFactory<T>::HideFeature_NewIndicator(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("tag"));
}

// 0024fa98
template <typename T>
void CardFactory<T>::HideFeature_EmptySlotLock(SItemCard* card)
{
    blSingleton<blEffectManager>::Instance()->RemoveButton(card->pCard, BlHash("unlock_btn"));
}

// 0024fac8
template <typename T>
void CardFactory<T>::HideFeature_UnlockPlayerSlot(SItemCard* card)
{
    blSingleton<blEffectManager>::Instance()->RemoveButton(card->pCard, BlHash("unlock_btn"));
}

// 002f5f14
template <typename T>
bool CardFactory<T>::TestFeature(SItemCard* card, u32 feature)
{
    return (card->features & feature) != 0;
}

// 002f8ee4
template <typename T>
void CardFactory<T>::CreateFeature_BuySellUseButton(SItemCard* card)
{
    card->pCard->ShowBl2DSprite(BlHash("buy_sell_btn_marker"), 0);
}

// 002f8f0c
template <typename T>
void CardFactory<T>::CreateFeature_NewIndicator(SItemCard* card)
{
    card->pCard->ShowBl2DSprite(BlHash("tag"), 0);
}

// 002535d0
template <typename T>
void CardFactory<T>::FadeCard(SItemCard* card, u32 colour, f32 fade)
{
    card->fade = fade;
    u32 faded = BlColour_Fade(colour, fade);
    card->pCard->ColourBl2DSprite(BlHash("card_back"), faded);
    card->pCard->ColourBl2DSprite(BlHash("card"), faded);
}

// 0024b93c
template <typename T>
void CardFactory<T>::UnhighlightCard(blSceneObject* card)
{
    card->HideBl2DSprite(BlHash("item_select_glow"));
    card->HideBl2DSprite(BlHash("equipped_item_a"));
    card->HideBl2DSprite(BlHash("equipped_item_b"));
    card->HideBl2DSprite(BlHash("equipped_item_corner"));
}

// 002f6360
template <typename T>
void CardFactory<T>::CreateFeature_Flippable(SItemCard* card)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->MakeButton<T>(card->pCard, BlHash("more_info_btn"), BlHash("more_info_btn_down"), card->pListener,
        card->onPress, 0, card->pCard, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<T>(card->pCard, BlHash("back_btn"), BlHash("back_btn_down"), card->pListener,
        card->onFlip, 0, card->pCard, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->DisableButton(card->pCard, BlHash("back_btn"), 1);
}

// 002f6954
template <typename T>
void CardFactory<T>::CreateFeature_Trashable(SItemCard* card)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    card->pCard->ShowBl2DSprite(BlHash("trash_btn"), 0);
    card->pCard->ShowBl2DSprite(BlHash("trash_btn_down"), 0);
    effects->MakeButton<T>(card->pCard, BlHash("trash_btn"), BlHash("trash_btn_down"), card->pListener,
        card->onTrash, 0, card->pObject, 0, 0, blEffectManager::kDefaultButtonSound);
}

// 002f6fc8
template <typename T>
void CardFactory<T>::CreateFeature_ItemLevel(SItemCard* card, u32 level)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    char text[32];
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", level);
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("item_level_text") + id, text,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
        __LINE__);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("level_text"), font);
    card->pCard->ShowBl2DSprite(BlHash("level_text"), 0);
}

// 002f7330
template <typename T>
void CardFactory<T>::CreateFeature_TextDescription(SItemCard* card, const char* text)
{
    if (text == nullptr)
        return;
    const char* localized = blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81);
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    u32 size = GetTextBufferSize(localized);
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("text_description") + id, localized,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, size, static_cast<blTextAlign>(2), 4, __FILE__,
        __LINE__);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("text_description"), font);
    card->pCard->ShowBl2DSprite(BlHash("text_description"), 0);
}

// 002f95b8
template <typename T>
void CardFactory<T>::HighlightCard(blSceneObject* card, u32 colour, u32 slot)
{
    card->ShowBl2DSprite(BlHash("item_select_glow"), 0);
    card->ColourBl2DSprite(BlHash("item_select_glow"), colour);
    if (slot == 0) {
        card->ShowBl2DSprite(BlHash("equipped_item_a"), 0);
        card->ShowBl2DSprite(BlHash("equipped_item_corner"), 0);
        card->ColourBl2DSprite(BlHash("equipped_item_a"), colour);
        card->ColourBl2DSprite(BlHash("equipped_item_corner"), colour);
    } else if (slot == 1) {
        card->ShowBl2DSprite(BlHash("equipped_item_b"), 0);
        card->ShowBl2DSprite(BlHash("equipped_item_corner"), 0);
        card->ColourBl2DSprite(BlHash("equipped_item_b"), colour);
        card->ColourBl2DSprite(BlHash("equipped_item_corner"), colour);
    }
}

// 002f5494
template <typename T>
void CardFactory<T>::PopulateCustomizationData(SItemCard* card, CustomizationManager::SCustomization* customization)
{
    if (customization == nullptr)
        return;
    BlMemZero(&card->item, sizeof(card->item));
    card->item.goods14 = customization->unknown24;
    card->item.goods0C = customization->unknown20;
    card->item.equipment14 = customization->unknown1C;
    card->item.equipment08 = customization->unknown28;
    card->item.equipment04 = customization->unknown28;
    ProcessAttribsData(card, card->pObject, nullptr);
    card->item.bonuses[1] = card->item.bonuses[1] + static_cast<f32>(customization->bonus44);
    card->item.bonuses[2] = card->item.bonuses[2] + static_cast<f32>(customization->bonus3C);
    card->item.bonuses[3] = card->item.bonuses[3] + static_cast<f32>(customization->bonus40);
    card->item.bonuses[0] = card->item.bonuses[0] + static_cast<f32>(customization->bonus38);
    if (card->item.bonuses[1] == 0.0f && card->item.bonuses[2] == 0.0f && card->item.bonuses[3] == 0.0f &&
        card->item.bonuses[0] == 0.0f)
        card->features &= ~kFeature_Flippable;
}

// 002f4340
template <typename T>
typename CardFactory<T>::SItemCard CardFactory<T>::CreateCard(const char* name, blLevelObject* object, int unknown,
    CustomizationManager::SCustomization* customization, u32 features, T* listener, Callback onPress,
    Callback onFlip, Callback onTrash)
{
    SItemCard card;
    card.state = 7;
    card.features = 0;
    card.pCard = blSceneObject::CreateAsBl2D("new_item_card.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    card.pSprite = nullptr;
    card.pCard->SetUniqueID(BlHash(name));
    card.pListener = listener;
    card.onPress = onPress;
    card.onFlip = onFlip;
    card.onTrash = onTrash;
    card.unknownC0 = unknown;
    card.fade = 0.0f;
    card.buffIcons[0] = nullptr;
    card.buffIcons[1] = nullptr;
    card.buffIcons[2] = nullptr;
    card.buffIcons[3] = nullptr;
    card.metatype = object != nullptr ? object->GetMetatype() : 0;
    BaseCard(&card);
    card.pObject = object;
    card.pCustomization = customization;
    SetCardFeatures(&card, features);
    PopulateCustomizationData(&card, card.pCustomization);
    Create(&card);
    return card;
}

// 0024ac88
template <typename T>
typename CardFactory<T>::SItemCard CardFactory<T>::CreateCard(const char* name, blLevelObject* object,
    Inventory* inventory, int unknown, u32 features, T* listener, Callback onPress, Callback onFlip,
    Callback onTrash, u32 unknown68)
{
    SItemCard card;
    BlMemZero(&card.item, sizeof(card.item));
    BlMemZero(&card, sizeof(card));
    card.state = 7;
    card.features = 0;
    card.pCard = blSceneObject::CreateAsBl2D("new_item_card.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    card.pSprite = nullptr;
    card.pCard->SetUniqueID(BlHash(name));
    card.pListener = listener;
    card.onPress = onPress;
    card.onFlip = onFlip;
    card.onTrash = onTrash;
    card.unknownC0 = unknown;
    card.fade = 0.0f;
    card.buffIcons[0] = nullptr;
    card.buffIcons[1] = nullptr;
    card.buffIcons[2] = nullptr;
    card.buffIcons[3] = nullptr;
    card.metatype = object != nullptr ? object->GetMetatype() : 0;
    BaseCard(&card);
    card.pObject = object;
    SetCardFeatures(&card, features);
    if (inventory != nullptr)
        PopulateItemData(&card, inventory);
    card.item.unknown68 = unknown68;
    Create(&card);
    return card;
}

// 002f5624
template <typename T>
void CardFactory<T>::Create(SItemCard* card)
{
    blLevelObject* object = card->pObject;
    if (TestFeature(card, kFeature_Customization))
        CreateFeature_Customization(card, card->pCustomization);
    if (TestFeature(card, kFeature_SpriteReplacement))
        CreateFeature_SpriteReplacement(card, object->GetSceneObject()->Duplicate());
    if (TestFeature(card, kFeature_Flippable))
        CreateFeature_Flippable(card);
    if (TestFeature(card, kFeature_Ammunition))
        CreateFeature_Ammunition(card, card->item.ammoType, card->item.current, card->item.maximum);
    if (TestFeature(card, kFeature_Trashable))
        CreateFeature_Trashable(card);
    if (TestFeature(card, kFeature_DurabilityIcon))
        CreateFeature_DurabilityIcon(card, card->item.equipment04, card->item.equipment08);
    if (TestFeature(card, kFeature_ItemLevel))
        CreateFeature_ItemLevel(card, card->item.equipment14);
    if (TestFeature(card, kFeature_BuffIcons))
        CreateFeature_BuffIcons(card, static_cast<u32>(card->item.bonuses[0]), static_cast<u32>(card->item.bonuses[1]),
            static_cast<u32>(card->item.bonuses[2]), static_cast<u32>(card->item.bonuses[3]));
    if (TestFeature(card, kFeature_TextDescription))
        CreateFeature_TextDescription(card, card->item.description);
    if (TestFeature(card, kFeature_StatFields))
        CreateFeature_StatFields(card, static_cast<u32>(card->item.bonuses[0]),
            static_cast<u32>(card->item.bonuses[1]), static_cast<u32>(card->item.bonuses[2]),
            static_cast<u32>(card->item.bonuses[3]), card->item.weapon00);

    if (TestFeature(card, kFeature_ItemCost)) {
        if (card->unknownC0 == 0) {
            CreateFeature_ItemCost(card, card->item.goods14, card->item.goods0C);
        } else {
            u32 gold = card->item.goods18;
            u32 cash = card->item.goods10;
            // a worn item sells for its share of durability, at least a fifth
            if (card->item.equipment04 < card->item.equipment08 && card->item.equipment08 != 0) {
                f32 ratio = BlMax(0.2f, static_cast<f32>(card->item.equipment04) /
                                            static_cast<f32>(card->item.equipment08));
                gold = static_cast<u32>(static_cast<f32>(gold) * ratio);
                cash = static_cast<u32>(static_cast<f32>(cash) * ratio);
            }
            CreateFeature_ItemCost(card, gold, cash);
        }
    } else if (TestFeature(card, kFeature_RepairCost)) {
        EquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(card->pObject->GetComponent(kEquipmentComponent_Name));
        if (equipment != nullptr && equipment->GetAttributes()->unknown04 < equipment->GetAttributes()->unknown08) {
            f32 level = static_cast<f32>(equipment->GetAttributes()->unknown14);
            u32 base = static_cast<u32>(level + level);
            f32 ratio = equipment->GetAttributes()->unknown04 / equipment->GetAttributes()->unknown08;
            u32 percent = static_cast<u32>(ratio * 100.0f);
            u32 scale = static_cast<u32>(4.0f - ratio * 4.0f);
            CreateFeature_RepairCost(card, percent, BlMax(scale * base, base));
        }
    } else if (TestFeature(card, kFeature_AmmoItemCost)) {
        if (card->unknownC0 == 0)
            CreateFeature_AmmoItemCost(card, card->item.goods14, card->item.goods0C);
        else
            CreateFeature_AmmoItemCost(card, card->item.goods18, card->item.goods10);
    }

    if (TestFeature(card, kFeature_DamageType))
        CreateFeature_DamageType(card, card->item.weapon14);
    if (TestFeature(card, kFeature_StackCounter))
        CreateFeature_StackCounter(card, card->item.current, card->item.maximum);
    if (TestFeature(card, kFeature_BuySellUseButton))
        CreateFeature_BuySellUseButton(card);
    if (TestFeature(card, kFeature_NewIndicator))
        CreateFeature_NewIndicator(card);
    if (TestFeature(card, kFeature_EmptySlotLock)) {
        Inventory* inventory = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory();
        zamf::SSlotCost cost = inventory->GetInventorySlotCost();
        CreateFeature_EmptySlotLock(card, cost);
    }
    if (TestFeature(card, kFeature_UnlockPlayerSlot)) {
        CreateFeature_UnlockPlayerSlot(card, blSingleton<EpisodeManager>::Instance()->GetPlayer(), card->item.unknown68);
        HighlightCard(card->pCard, BlColour_FromHexString("D95181"), 2);
    }
}

// 002f8d2c
template <typename T>
void CardFactory<T>::CreateFeature_StackCounter(SItemCard* card, u32 current, u32 maximum)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    char text[32];
    if (TestFeature(card, kFeature_InfiniteStack)) {
        BlMemZero(text, sizeof(text));
        AddRichTextIcon(text, sizeof(text), kZAMF_FontIcon_Infinity, 0);
    } else if (card->item.isStackable != 0) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", current, maximum);
    } else {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", current);
    }
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("ammo_total_text") + id, text,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
        __LINE__);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("ammo_amount_text"), font);
    card->pCard->ShowBl2DSprite(BlHash("ammo_amount_bg"), 0);
    card->pCard->ShowBl2DSprite(BlHash("ammo_amount_text"), 0);
    if (card->item.isStackable != 0 || card->item.isItem != 0) {
        HideFeature_StatFields(card);
        HideFeature_ItemLevel(card);
        HideFeature_DurabilityIcon(card);
    }
}

// 002f5f30
template <typename T>
void CardFactory<T>::CreateFeature_Customization(SItemCard* card, CustomizationManager::SCustomization* customization)
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    card->pCard->SetAnimState(blSceneObject::kBl2DAnimState2, customization->slot, 0);
    CustomizationManager::SCustomization* base = customization->pBase;
    if (base == nullptr) {
        customizations->HidePartsForSlot(card->pCard, customization->slot, 0);
        return;
    }
    customizations->HidePartsForSlot(card->pCard, base->slot, 0);
    if (character->GetGender() == 2) {
        card->pCard->ShowBl2DSprite(BlHash("body_girl"), 0);
        card->pCard->HideBl2DSprite(BlHash("body_boy"));
    } else {
        card->pCard->HideBl2DSprite(BlHash("body_girl"));
        card->pCard->ShowBl2DSprite(BlHash("body_boy"), 0);
    }
    for (u32 i = 0; i < base->partCount; i++) {
        blSceneObject* part = customizations->LoadCustomizationPartEx(&base->parts[i], kZAMF_TemporaryAtlas, 1);
        if (part != nullptr) {
            CustomizationManager::SPartInfo info = customizations->GetPartInfo(&base->parts[i]);
            info.colour = customization->colour;
            customizations->ColourPart(part, info, character, base->slot);
            part->EnableAutomaticReload();
            render->RegisterBl2DSpriteReplacement(card->pCard, info.sprite, part);
            card->pCard->ShowBl2DSprite(info.sprite, 0);
        }
    }
}

// 002f9a20
template <typename T>
void CardFactory<T>::HideFeature_StatFields(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("health_v1"));
    card->pCard->HideBl2DSprite(BlHash("health_v2_1"));
    card->pCard->HideBl2DSprite(BlHash("health_v2_2"));
    card->pCard->HideBl2DSprite(BlHash("health_v3_1"));
    card->pCard->HideBl2DSprite(BlHash("health_v3_2"));
    card->pCard->HideBl2DSprite(BlHash("health_v3_3"));
    card->pCard->HideBl2DSprite(BlHash("health_v4_1"));
    card->pCard->HideBl2DSprite(BlHash("health_v4_2"));
    card->pCard->HideBl2DSprite(BlHash("health_v4_3"));
    card->pCard->HideBl2DSprite(BlHash("health_v4_4"));
    card->pCard->HideBl2DSprite(BlHash("luck_v1"));
    card->pCard->HideBl2DSprite(BlHash("luck_v2_1"));
    card->pCard->HideBl2DSprite(BlHash("luck_v2_2"));
    card->pCard->HideBl2DSprite(BlHash("luck_v3_1"));
    card->pCard->HideBl2DSprite(BlHash("luck_v3_2"));
    card->pCard->HideBl2DSprite(BlHash("luck_v3_3"));
    card->pCard->HideBl2DSprite(BlHash("luck_v4_1"));
    card->pCard->HideBl2DSprite(BlHash("luck_v4_2"));
    card->pCard->HideBl2DSprite(BlHash("luck_v4_3"));
    card->pCard->HideBl2DSprite(BlHash("luck_v4_4"));
    card->pCard->HideBl2DSprite(BlHash("attack_v1"));
    card->pCard->HideBl2DSprite(BlHash("attack_v2_1"));
    card->pCard->HideBl2DSprite(BlHash("attack_v2_2"));
    card->pCard->HideBl2DSprite(BlHash("attack_v3_1"));
    card->pCard->HideBl2DSprite(BlHash("attack_v3_2"));
    card->pCard->HideBl2DSprite(BlHash("attack_v3_3"));
    card->pCard->HideBl2DSprite(BlHash("attack_v4_1"));
    card->pCard->HideBl2DSprite(BlHash("attack_v4_2"));
    card->pCard->HideBl2DSprite(BlHash("attack_v4_3"));
    card->pCard->HideBl2DSprite(BlHash("attack_v4_4"));
    card->pCard->HideBl2DSprite(BlHash("energy_v1"));
    card->pCard->HideBl2DSprite(BlHash("energy_v2_1"));
    card->pCard->HideBl2DSprite(BlHash("energy_v2_2"));
    card->pCard->HideBl2DSprite(BlHash("energy_v3_1"));
    card->pCard->HideBl2DSprite(BlHash("energy_v3_2"));
    card->pCard->HideBl2DSprite(BlHash("energy_v3_3"));
    card->pCard->HideBl2DSprite(BlHash("energy_v4_1"));
    card->pCard->HideBl2DSprite(BlHash("energy_v4_2"));
    card->pCard->HideBl2DSprite(BlHash("energy_v4_3"));
    card->pCard->HideBl2DSprite(BlHash("energy_v4_4"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v1"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v2_1"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v2_2"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v3_1"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v3_2"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v3_3"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v4_1"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v4_2"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v4_3"));
    card->pCard->HideBl2DSprite(BlHash("amount_marker_v4_4"));
}

// 002f741c
template <typename T>
void CardFactory<T>::CreateFeature_StatFields(SItemCard* card, u32 health, u32 attack, u32 energy, u32 luck, u32 unused)
{
    struct SStatField {
        u32 value;
        const char* unknown;
        const char* name;
    };
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    const char* healthName = "health_v%s";
    const char* attackName = "attack_v%s";
    const char* energyName = "energy_v%s";
    const char* luckName = "luck_v%s";
    const char* singleFormat = "%u";
    const char* multiFormat = "%u_%u";
    SStatField fields[4];
    u32 count = 0;
    if (health != 0) {
        fields[count].value = health;
        fields[count].unknown = "";
        fields[count].name = healthName;
        count++;
    }
    if (attack != 0) {
        fields[count].value = attack;
        fields[count].unknown = "";
        fields[count].name = attackName;
        count++;
    }
    if (luck != 0) {
        fields[count].value = luck;
        fields[count].unknown = "";
        fields[count].name = luckName;
        count++;
    }
    if (energy != 0) {
        fields[count].value = energy;
        fields[count].unknown = "";
        fields[count].name = energyName;
        count++;
    }
    char variant[32];
    char value[32];
    char sprite[128];
    char marker[128];
    for (u32 i = 0; i < count; i++) {
        // one field is "_v1", more are "_v<count>_<n>"
        const char* format = count >= 2 ? multiFormat : singleFormat;
        u32 amount = fields[i].value;
        BlStrPrintf(__FILE__, __LINE__, variant, sizeof(variant), format, count, i + 1);
        BlStrPrintf(__FILE__, __LINE__, sprite, sizeof(sprite), fields[i].name, variant);
        BlStrPrintf(__FILE__, __LINE__, marker, sizeof(marker), "amount_marker_v%s", variant);
        u32 spriteHash = BlHash(sprite);
        u32 markerHash = BlHash(marker);
        BlStrPrintf(__FILE__, __LINE__, value, sizeof(value), "%u", amount);
        blSceneObject* font = blSceneObject::CreateAsFont(id + markerHash, value, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        render->RegisterBl2DSpriteReplacement(card->pCard, markerHash, font);
        card->pCard->ShowBl2DSprite(spriteHash, 0);
        card->pCard->ShowBl2DSprite(markerHash, 0);
    }
    if (card->item.isStackable == 0 && card->item.isItem == 0)
        HideFeature_TextDescription(card);
    if (card->item.isWeapon == 0)
        return;

    u32 damageMarker = BlHash("base_damage_marker");
    char damage[128];
    BlStrPrintf(__FILE__, __LINE__, damage, sizeof(damage), "%u", card->item.weapon00);
    blSceneObject* font = blSceneObject::CreateAsFont(id + damageMarker, damage, GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(0), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card->pCard, damageMarker, font);
    switch (L_GetWeaponType(card->pObject)) {
    case 0:
        card->pCard->ShowBl2DSprite(BlHash("attack_icon"), 0);
        break;
    case 1:
    case 2:
    case 3:
        card->pCard->ShowBl2DSprite(BlHash("ranged_icon"), 0);
        break;
    case 4:
    case 7:
        card->pCard->ShowBl2DSprite(BlHash("explosive_icon"), 0);
        break;
    default:
        card->pCard->ShowBl2DSprite(BlHash("unarmed_icon"), 0);
        break;
    }
    card->pCard->ShowBl2DSprite(BlHash("base_damage_marker"), 0);
}

// 002f70c8
template <typename T>
void CardFactory<T>::CreateFeature_BuffIcons(SItemCard* card, u32 health, u32 attack, u32 energy, u32 luck)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* icons[4];
    u32 count = 0;
    if (health != 0) {
        icons[count] = blSceneObject::CreateAsSprite(kZAMF_FontIcon_HealthPlus, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        card->buffIcons[0] = icons[count];
        count++;
    }
    if (attack != 0) {
        icons[count] = blSceneObject::CreateAsSprite(kZAMF_FontIcon_AttackPlus, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        card->buffIcons[1] = icons[count];
        count++;
    }
    if (energy != 0) {
        icons[count] = blSceneObject::CreateAsSprite(kZAMF_FontIcon_EnergyPlus, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        card->buffIcons[2] = icons[count];
        count++;
    }
    if (luck != 0) {
        icons[count] = blSceneObject::CreateAsSprite(kZAMF_FontIcon_LuckPlus, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        card->buffIcons[3] = icons[count];
        count++;
    }
    char name[32];
    for (u32 i = 0; i < count; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "buff_%u_marker", i + 1);
        u32 marker = BlHash(name);
        icons[i]->FlipY();
        render->RegisterBl2DSpriteReplacement(card->pCard, marker, icons[i]);
        card->pCard->ShowBl2DSprite(marker, 0);
        if (icons[i]->GetRenderStyle() == 3)
            icons[i]->SetPosition(icons[i]->GetRealWidth() * 0.5f, icons[i]->GetRealHeight() * 0.5f);
    }
}

// 002f60f4
template <typename T>
void CardFactory<T>::CreateFeature_SpriteReplacement(SItemCard* card, blSceneObject* sprite)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blLevelObject* object = card->pObject;
    if (sprite->GetRenderStyle() == 3)
        sprite->SetPosition(sprite->GetRealWidth() * 0.5f, sprite->GetRealHeight() * 0.5f);
    if (card->item.isWeapon != 0) {
        card->pCard->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("weapons"), 0);
        EquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(object->GetComponent(kEquipmentComponent_Name));
        zamf::SEquipmentComponent* attributes = equipment->GetAttributes();
        if (attributes != nullptr)
            sprite->ColourBl2DSprite(BlHash("cm"), attributes->colour);
        sprite->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("icon"), 0);
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("default_item_marker"), sprite);
    } else if (card->item.isStackable != 0) {
        card->pCard->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("ammo"), 0);
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("default_item_marker"), sprite);
    } else if (card->item.isItem != 0) {
        card->pCard->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("ammo"), 0);
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("default_item_marker"), sprite);
        ItemComponent* item = static_cast<ItemComponent*>(object->GetComponent(kItemComponent_Name));
        zamf::SItemComponent* attributes = item->GetAttributes();
        if (attributes != nullptr)
            sprite->SetColour(attributes->colour, 0xffffffff);
    } else if (card->item.isEquipment != 0) {
        sprite->GetSpriteInfo()->material = kZAMF_UIMaterial;
        card->pCard->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("ammo"), 0);
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("default_item_marker"), sprite);
    }
    card->pSprite = sprite;
}

// 002f790c
template <typename T>
void CardFactory<T>::CreateFeature_ItemCost(SItemCard* card, u32 gold, u32 cash)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    blSceneObject* goldText = nullptr;
    blSceneObject* cashText = nullptr;
    char goldString[32];
    char cashString[32];
    if (gold != 0) {
        BlStrPrintf(__FILE__, __LINE__, goldString, sizeof(goldString), "%u", gold);
        goldText = blSceneObject::CreateAsFont(BlHash("gold_amount_text") + id, goldString, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        goldText->SetAnchor(static_cast<bl2DAnchor>(4));
    }
    if (cash != 0) {
        BlStrPrintf(__FILE__, __LINE__, cashString, sizeof(cashString), "%u", cash);
        cashText = blSceneObject::CreateAsFont(BlHash("cash_amount_text") + id, cashString, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        cashText->SetAnchor(static_cast<bl2DAnchor>(4));
    }
    if (gold != 0 && cash != 0) {
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("gold_amount_text_left"), goldText);
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("cash_amount_text_right"), cashText);
        card->pCard->ShowBl2DSprite(BlHash("gold_amount_text_left"), 0);
        card->pCard->ShowBl2DSprite(BlHash("gold_skull_left"), 0);
        card->pCard->ShowBl2DSprite(BlHash("cash_amount_text_right"), 0);
        card->pCard->ShowBl2DSprite(BlHash("cash_right"), 0);
        card->pCard->ShowBl2DSprite(BlHash("gold_lip"), 0);
    } else if (gold != 0 && cash == 0) {
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("gold_amount_text_centre"), goldText);
        card->pCard->ShowBl2DSprite(BlHash("gold_amount_text_centre"), 0);
        card->pCard->ShowBl2DSprite(BlHash("gold_skull_centre"), 0);
        card->pCard->ShowBl2DSprite(BlHash("gold_lip"), 0);
    } else if (cash != 0 && gold == 0) {
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("cash_amount_text_centre"), cashText);
        card->pCard->ShowBl2DSprite(BlHash("cash_amount_text_centre"), 0);
        card->pCard->ShowBl2DSprite(BlHash("cash_centre"), 0);
        card->pCard->ShowBl2DSprite(BlHash("cash_lip"), 0);
    }
}

// 002f7c64
template <typename T>
void CardFactory<T>::CreateFeature_RepairCost(SItemCard* card, u32 percent, u32 cost)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    char percentString[32];
    char costString[32];
    BlStrPrintf(__FILE__, __LINE__, percentString, sizeof(percentString), "%u%%%% ", percent);
    blSceneObject* percentText = blSceneObject::CreateAsFont(BlHash("Durability_text") + id, percentString,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(0), 1, __FILE__,
        __LINE__);
    if (percent > 0x42)
        percentText->SetColour(kCardColour_GreenDurabilityText, 0xffffffff);
    else if (percent > 0xa)
        percentText->SetColour(kCardColour_YellowDurabilityText, 0xffffffff);
    else
        percentText->SetColour(kCardColour_RedDurabilityText, 0xffffffff);
    BlStrPrintf(__FILE__, __LINE__, costString, sizeof(costString), "%u", cost);
    blSceneObject* costText = blSceneObject::CreateAsFont(BlHash("cash_amount_text") + id, costString,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(0), 1, __FILE__,
        __LINE__);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("gold_amount_text_left"), percentText);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("cash_amount_text_right"), costText);
    card->pCard->ShowBl2DSprite(BlHash("gold_amount_text_left"), 0);
    card->pCard->ShowBl2DSprite(BlHash("cash_amount_text_right"), 0);
    card->pCard->ShowBl2DSprite(BlHash("cash_right"), 0);
}

// 002f6498
template <typename T>
void CardFactory<T>::CreateFeature_Ammunition(SItemCard* card, u32 ammoType, u32 current, u32 maximum)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    if (maximum == 0 || ammoType == 0) {
        card->pCard->HideBl2DSprite(BlHash("ammunition_amount_marker"));
        card->pCard->HideBl2DSprite(BlHash("ammunition_bar_bg"));
        card->pCard->HideBl2DSprite(BlHash("ammunition_bar"));
        card->pCard->HideBl2DSprite(BlHash("ammunition_icon_marker"));
        card->pCard->HideBl2DSprite(BlHash("ammunition_bg"));
        return;
    }
    u32 shown = BlMin(current, maximum);
    f32 ratio = static_cast<f32>(shown) / static_cast<f32>(maximum);
    if (ratio > 1.0f)
        ratio = 1.0f;
    char text[128];
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", shown, maximum);
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("ammunition_amount_marker") + id, text,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
        __LINE__);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("ammunition_amount_marker"), font);
    card->pCard->ColourBl2DSprite(BlHash("ammunition_bg"), BlColour_Fade(kCardColour_AmmoBar, card->fade));
    card->pCard->ColourBl2DSprite(BlHash("ammunition_bar_bg"), BlColour_Fade(kCardColour_AmmoBar_Back, card->fade));
    card->pAmmoBar = blSceneObject::CreateAsThreePatch(BlHash("item_card_bar_middle"), BlHash("item_card_bar_middle"),
        BlHash("item_card_bar_right"), GetAtlasForDevice(kZAMF_UIAtlasName), kZAMF_UIMaterial);
    card->pAmmoBar->SetColour(kCardColour_AmmoBar, 0xffffffff);
    card->pAmmoBar->SetAnchor(static_cast<bl2DAnchor>(3));
    card->pAmmoBar->SetWidth(ratio * 74.0f);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("ammunition_bar"), card->pAmmoBar);
    card->pAmmoIcon = blSceneObject::CreateAsSprite(L_GetAmmoIcon(ammoType), kZAMF_UIMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    card->pAmmoIcon->SetPosition(card->pAmmoIcon->GetRealWidth() * 0.5f, card->pAmmoIcon->GetRealHeight() * 0.5f);
    card->pAmmoIcon->FlipY();
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("ammunition_icon_marker"), card->pAmmoIcon);
    card->pCard->ShowBl2DSprite(BlHash("ammunition_amount_marker"), 0);
    card->pCard->ShowBl2DSprite(BlHash("ammunition_bar_bg"), 0);
    card->pCard->ShowBl2DSprite(BlHash("ammunition_bar"), 0);
    card->pCard->ShowBl2DSprite(BlHash("ammunition_icon_marker"), 0);
    card->pCard->ShowBl2DSprite(BlHash("ammunition_bg"), 0);
    if (BlFloatEqu(ratio, 0.0f, 0.01f))
        card->pCard->HideBl2DSprite(BlHash("ammunition_bar"));
}

// 002f6a30
template <typename T>
void CardFactory<T>::CreateFeature_DurabilityIcon(SItemCard* card, u32 current, u32 maximum)
{
    if (maximum == 0)
        return;
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    u32 textColour = 0xffffffff;
    u32 backColour;
    u32 frontColour = 0xffffffff;
    card->pCard->HideBl2DSprite(BlHash("item_health_bar_back"));
    card->pCard->HideBl2DSprite(BlHash("item_health_bar"));
    f32 ratio = maximum == 0 ? 0.0f : static_cast<f32>(current) / static_cast<f32>(maximum);
    if (ratio > 1.0f)
        ratio = 1.0f;
    if (ratio >= 0.6666667f) {
        card->pCard->ShowBl2DSprite(BlHash("green_durability"), 0);
        card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
        card->pCard->ShowBl2DSprite(BlHash("item_health_bar"), 0);
        backColour = kCardColour_GreenDurabilityBar_Back;
        frontColour = kCardColour_GreenDurabilityBar_Front;
    } else if (static_cast<f64>(ratio) >= 0.2) {
        card->pCard->ShowBl2DSprite(BlHash("yellow_durability"), 0);
        card->pCard->ShowBl2DSprite(BlHash("yellow_durability_front"), 0);
        card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
        card->pCard->ShowBl2DSprite(BlHash("item_health_bar"), 0);
        backColour = kCardColour_YellowDurabilityBar_Back;
        frontColour = kCardColour_YellowDurabilityBar_Front;
    } else {
        card->pCard->ShowBl2DSprite(BlHash("red_durability"), 0);
        card->pCard->ShowBl2DSprite(BlHash("broken_front"), 0);
        card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
        card->pCard->HideBl2DSprite(BlHash("item_health_bar"));
        textColour = kCardColour_RedDurabilityText;
        backColour = kCardColour_RedDurabilityBar_Back;
    }
    card->pCard->ColourBl2DSprite(BlHash("item_health_bar_back"), backColour);
    card->pCard->ColourBl2DSprite(BlHash("item_health_bar"), frontColour);
    u32 marker = BlHash("durability_amount_marker");
    char text[32];
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", current, maximum);
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("durability_amount_text") + id, text,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 0, __FILE__,
        __LINE__);
    font->SetAnchor(static_cast<bl2DAnchor>(4));
    render->RegisterBl2DSpriteReplacement(card->pCard, marker, font);
    card->pCard->ColourBl2DSprite(BlHash("default_item_marker"), textColour);
    if (card->pSprite != nullptr)
        card->pSprite->SetColour(textColour, 0xffffffff);
    card->pDurabilityBar = blSceneObject::CreateAsThreePatch(BlHash("item_card_bar_middle"),
        BlHash("item_card_bar_middle"), BlHash("item_card_bar_right"), GetAtlasForDevice(kZAMF_UIAtlasName),
        kZAMF_UIMaterial);
    card->pDurabilityBar->SetWidth(ratio * 98.0f);
    card->pDurabilityBar->SetColour(frontColour, 0xffffffff);
    card->pDurabilityBar->SetAnchor(static_cast<bl2DAnchor>(3));
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("item_health_bar"), card->pDurabilityBar);
    card->pCard->ShowBl2DSprite(BlHash("durability_amount_marker"), 0);
    card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
    card->pCard->ShowBl2DSprite(BlHash("item_health_bar"), 0);
    if (BlFloatEqu(ratio, 0.0f, 0.1f))
        card->pCard->HideBl2DSprite(BlHash("item_health_bar"));
}

// 002f7ea0
template <typename T>
void CardFactory<T>::CreateFeature_AmmoItemCost(SItemCard* card, u32 gold, u32 cash)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    blSceneObject* goldText = nullptr;
    blSceneObject* cashText = nullptr;
    char quantity[128];
    char goldString[128];
    char cashString[128];
    if (card->unknownC0 != 0)
        BlStrPrintf(__FILE__, __LINE__, quantity, sizeof(quantity), "x%u", card->item.current);
    else
        BlStrPrintf(__FILE__, __LINE__, quantity, sizeof(quantity), "x%u", card->item.item08);
    blSceneObject* quantityText = blSceneObject::CreateAsFont(BlHash("quantity_text") + id, quantity,
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    quantityText->SetAnchor(static_cast<bl2DAnchor>(4));
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("quantity_text"), quantityText);
    card->pCard->ShowBl2DSprite(BlHash("quantity_text"), 0);
    if (gold != 0) {
        BlStrPrintf(__FILE__, __LINE__, goldString, sizeof(goldString), "%u", gold);
        goldText = blSceneObject::CreateAsFont(BlHash("gold_amount_text") + id, goldString, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        goldText->SetAnchor(static_cast<bl2DAnchor>(4));
        goldText->SetColour(BlColour_FromHexString("d6cd66"), 0xffffffff);
        card->pCard->ShowBl2DSprite(BlHash("gold_lip"), 0);
    }
    if (cash != 0) {
        // the cash price scales with the share of a full stack
        u32 price = BlFloatCeiling(static_cast<f32>(cash) *
            (static_cast<f32>(card->item.current) / static_cast<f32>(card->item.item08)));
        BlStrPrintf(__FILE__, __LINE__, cashString, sizeof(cashString), "%u", price);
        cashText = blSceneObject::CreateAsFont(BlHash("cash_amount_text") + id, cashString, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        cashText->SetAnchor(static_cast<bl2DAnchor>(4));
        cashText->SetColour(BlColour_FromHexString("a6e3ce"), 0xffffffff);
        card->pCard->ShowBl2DSprite(BlHash("cash_lip"), 0);
    }
    if (gold != 0 && cash != 0) {
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("gold_amount_text_left"), goldText);
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("cash_amount_text_right"), cashText);
        card->pCard->ShowBl2DSprite(BlHash("gold_amount_text_left"), 0);
        card->pCard->ShowBl2DSprite(BlHash("gold_skull_left"), 0);
        card->pCard->ShowBl2DSprite(BlHash("cash_amount_text_right"), 0);
        card->pCard->ShowBl2DSprite(BlHash("cash_right"), 0);
        card->pCard->ShowBl2DSprite(BlHash("gold_lip"), 0);
    } else if (gold != 0 && cash == 0) {
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("gold_amount_text_centre"), goldText);
        card->pCard->ShowBl2DSprite(BlHash("gold_amount_text_centre"), 0);
        card->pCard->ShowBl2DSprite(BlHash("gold_skull_centre"), 0);
    } else if (cash != 0 && gold == 0) {
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("cash_amount_text_centre"), cashText);
        card->pCard->ShowBl2DSprite(BlHash("cash_amount_text_centre"), 0);
        card->pCard->ShowBl2DSprite(BlHash("cash_centre"), 0);
    }
}

// 0024c3ac
template <typename T>
void CardFactory<T>::BaseCard(SItemCard* card)
{
    // the original hides each sprite with its own call, in this order
    static const char* const kSprites[] = {
        "ammo_amount_bg", "ammo_amount_text", "ammunition_amount_marker", "ammunition_bar", "ammunition_bar_bg",
        "ammunition_bg", "ammunition_icon_marker", "amount_marker_v1", "amount_marker_v2_1", "amount_marker_v2_2",
        "amount_marker_v3_1", "amount_marker_v3_2", "amount_marker_v3_3", "amount_marker_v4_1",
        "amount_marker_v4_2", "amount_marker_v4_3", "amount_marker_v4_4", "attack_icon", "attack_v1", "attack_v2_1",
        "attack_v2_2", "attack_v3_1", "attack_v3_2", "attack_v3_3", "attack_v4_1", "attack_v4_2", "attack_v4_3",
        "attack_v4_4", "back_btn", "back_btn_down", "base_damage_marker", "broken_front", "buff_1_marker",
        "buff_2_marker", "buff_3_marker", "buff_4_marker", "buy_sell_btn_marker", "cash_amount_text_centre",
        "cash_amount_text_right", "cash_centre", "cash_right", "durability_amount_marker", "empty_item_slot_icon_2",
        "energy_v1", "energy_v2_1", "energy_v2_2", "energy_v3_1", "energy_v3_2", "energy_v3_3", "energy_v4_1",
        "energy_v4_2", "energy_v4_3", "energy_v4_4", "equipped_item_a", "equipped_item_b", "equipped_item_corner",
        "explosive_symbol", "quantity_text", "gold_amount_text_centre", "gold_amount_text_left",
        "gold_skull_centre", "gold_skull_left", "green_durability", "health_v1", "health_v2_1", "health_v2_2",
        "health_v3_1", "health_v3_2", "health_v3_3", "health_v4_1", "health_v4_2", "health_v4_3", "health_v4_4",
        "item_health_bar", "item_health_bar_back", "item_select_glow", "level_required_marker", "level_text",
        "locked_item_icon", "locked_slot_icon", "locked_slot_price", "luck_v1", "luck_v2_1", "luck_v2_2",
        "luck_v3_1", "luck_v3_2", "luck_v3_3", "luck_v4_1", "luck_v4_2", "luck_v4_3", "luck_v4_4", "more_info_btn",
        "more_info_btn_down", "ranged_icon", "red_durability", "second_equipment_icon", "second_equipment_icon_2",
        "second_weapon_icon", "second_weapon_icon_2", "stars_anim_marker", "tag", "text_description", "trash_btn",
        "trash_btn_down", "unarmed_icon", "unlock_btn", "unlock_btn_down", "yellow_durability",
        "yellow_durability_front", "cash_left", "gold_cash_text_marker", "cash_lip", "gold_lip",
        "damage_type_marker", "damage_type_overlay", "damage_type_marker2", "damage_type_bg"
    };
    for (const char* name : kSprites)
        card->pCard->HideBl2DSprite(BlHash(name));
}

// 00252398
template <typename T>
void CardFactory<T>::CreateFeature_DamageType(SItemCard* card, u32 type)
{
    if (card->pDamageOverlay != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(card->pDamageOverlay);
        card->pDamageOverlay = nullptr;
    }
    if (card->pDamageIcon != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(card->pDamageIcon);
        card->pDamageIcon = nullptr;
    }
    const char* icon;
    const char* overlay = nullptr;
    const char* iconColour;
    const char* cardColour = nullptr;
    if (type == BlHash("poison")) {
        icon = "attack_icon_poison_wep";
        overlay = "item_card_poison";
        iconColour = "43e9b0";
        cardColour = "8dffd8";
    } else if (type == BlHash("frost")) {
        icon = "attack_icon_ice_wep";
        overlay = "item_card_frost";
        iconColour = "ffffffff";
        cardColour = "67e1ff";
    } else if (type == BlHash("electric")) {
        icon = "attack_icon_electrical_wep";
        overlay = "item_card_electric";
        iconColour = "70e9ff";
        cardColour = "67e1ff";
    } else if (type == BlHash("fire")) {
        icon = "attack_icon_flame_wep";
        overlay = "item_card_fire";
        iconColour = "ff7a38";
        cardColour = "ff835d";
    } else if (type == s_damageNormal) {
        icon = card->item.ammoType == 0 ? "attack_icon_melee_wep" : "attack_icon_ranged_wep";
        iconColour = "ffea00";
    } else {
        return;
    }
    card->pDamageIcon = blSceneObject::CreateAsSprite(BlHash(icon), kZAMF_DefaultMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    card->pDamageIcon2 = blSceneObject::CreateAsSprite(BlHash(icon), kZAMF_DefaultMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    if (overlay != nullptr) {
        card->pDamageOverlay = blSceneObject::CreateAsSprite(BlHash(overlay), kZAMF_DefaultMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
    }
    card->pDamageIcon2->SetColour(BlColour_FromHexString(iconColour), 0xffffffff);
    // the normal type resets the card to white
    u32 tint = cardColour != nullptr ? BlColour_FromHexString(cardColour) : 0xffffffff;
    card->pCard->ColourBl2DSprite(BlHash("card"), tint);
    tint = cardColour != nullptr ? BlColour_FromHexString(cardColour) : 0xffffffff;
    card->pCard->ColourBl2DSprite(BlHash("card_back"), tint);

    blSceneObject* sprites[3] = {card->pDamageOverlay, card->pDamageIcon, card->pDamageIcon2};
    const char* markers[3] = {"damage_type_overlay", "damage_type_marker", "damage_type_marker2"};
    for (u32 i = 0; i < 3; i++) {
        blSceneObject* sprite = sprites[i];
        if (sprite == nullptr)
            continue;
        sprite->FlipY();
        f32 x = sprite->GetWidth() / 2.0f;
        sprite->SetPosition(x, sprite->GetHeight() / -2.0f);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(card->pCard, BlHash(markers[i]),
            sprite);
        card->pCard->ShowBl2DSprite(BlHash(markers[i]), 0);
        if (i == 2)
            card->pCard->ShowBl2DSprite(BlHash("damage_type_bg"), 0);
    }
}

// 00252f4c
template <typename T>
void CardFactory<T>::CreateFeature_EmptySlotLock(SItemCard* card, const zamf::SSlotCost& cost)
{
    // cost.values[0] is the cash cost, values[1] the gold cost
    u32 cash = cost.values[0];
    u32 gold = cost.values[1];
    if (gold == 0 && cash == 0) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Invalid Purchase data",
            "D_ Card slot at 0 gold cost, 0 cash cost. This means either Alex deleted a row in slot_cost_table.csv "
            "without telling a programmer, or mistakenly set the costs to 0 in the middle of the table.");
        return;
    }
    char text[128];
    char printed[128];
    BlStrCpy(text, "", sizeof(text));
    if (cash != 0 && gold != 0) {
        // the original shows both icons without the amounts
        AddRichTextIcon(text, sizeof(text), kZAMF_FontIcon_Cash, 0);
        BlStrCat(text, " or", sizeof(text));
        AddRichTextIcon(text, sizeof(text), kZAMF_FontIcon_Gold, 0);
    } else if (cash != 0 && gold == 0) {
        AddRichTextIcon(text, sizeof(text), kZAMF_FontIcon_Cash, 0);
        BlStrPrintf(__FILE__, __LINE__, printed, sizeof(printed), "%s%u", text, cash);
        BlStrCpy(text, printed, sizeof(text));
    } else if (cash == 0 && gold != 0) {
        AddRichTextIcon(text, sizeof(text), kZAMF_FontIcon_Gold, 0);
        BlStrPrintf(__FILE__, __LINE__, printed, sizeof(printed), "%s%u", text, gold);
        BlStrCpy(text, printed, sizeof(text));
    }
    card->pCard->HideBl2DSprite(BlHash("empty_item_slot_icon"));
    card->pCard->ShowBl2DSprite(BlHash("empty_item_slot_icon_2"), 0);
    blSingleton<blEffectManager>::Instance()->MakeButton<T>(card->pCard, BlHash("unlock_btn"),
        BlHash("unlock_btn_down"), card->pListener, card->onTrash, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("slotlock_costtext"), text, GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(card->pCard,
        BlHash("locked_slot_price"), font);
    card->pCard->ShowBl2DSprite(BlHash("locked_slot_price"), 0);
    card->pCard->ShowBl2DSprite(BlHash("locked_slot_icon"), 0);
}

// 0025327c
template <typename T>
void CardFactory<T>::CreateFeature_UnlockPlayerSlot(SItemCard* card, DPlayer* player, u32 slot)
{
    // the player argument is not used: the costs come from the episode's player
    zamf::SSlotCost cost = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetEquipmentSlotCosts(slot);
    char text[128];
    char printed[128];
    BlStrCpy(text, "", sizeof(text));
    if (slot == 1) {
        AddRichTextIcon(text, sizeof(text), BlHash("mini_cash_icon"), 0);
        BlStrPrintf(__FILE__, __LINE__, printed, sizeof(printed), "%s%u", text, cost.values[0]);
        BlStrCpy(text, printed, sizeof(text));
        card->pCard->HideBl2DSprite(BlHash("second_equipment_icon_2"));
        card->pCard->ShowBl2DSprite(BlHash("second_weapon_icon_2"), 0);
    } else if (slot == 3) {
        AddRichTextIcon(text, sizeof(text), BlHash("mini_gold_icon"), 0);
        BlStrPrintf(__FILE__, __LINE__, printed, sizeof(printed), "%s%u", text, cost.values[1]);
        BlStrCpy(text, printed, sizeof(text));
        card->pCard->HideBl2DSprite(BlHash("second_weapon_icon_2"));
        card->pCard->ShowBl2DSprite(BlHash("second_equipment_icon_2"), 0);
    } else {
        return;
    }
    card->pCard->HideBl2DSprite(BlHash("empty_item_slot_icon"));
    card->pCard->HideBl2DSprite(BlHash("empty_item_slot_icon_2"));
    blSingleton<blEffectManager>::Instance()->MakeButton<T>(card->pCard, BlHash("unlock_btn"),
        BlHash("unlock_btn_down"), card->pListener, card->onTrash, 0, reinterpret_cast<void*>(static_cast<uintptr_t>(slot)),
        0, 0, blEffectManager::kDefaultButtonSound);
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("slotlock_costtext"), text, GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(card->pCard,
        BlHash("locked_slot_price"), font);
    card->pCard->ShowBl2DSprite(BlHash("locked_slot_price"), 0);
    card->pCard->ShowBl2DSprite(BlHash("locked_slot_icon"), 0);
}

// 0024ade0
template <typename T>
void CardFactory<T>::SwitchMode(SItemCard* card, u32 mode)
{
    if (card->state == mode)
        return;
    switch (mode) {
    case 0:
        NormalState(card);
        break;
    case 1:
        LockedState(card);
        break;
    case 2:
        BrokenState(card);
        break;
    case 3:
        DisabledState(card);
        break;
    case 4:
        EmptyState(card);
        break;
    case 5:
        EventRewardState(card);
        break;
    case 6:
        DeactivateState(card);
        break;
    }
}

// 0024b27c
template <typename T>
void CardFactory<T>::DestroyCard(SItemCard* card)
{
    if (TestFeature(card, kFeature_SpriteReplacement))
        HideFeature_SpriteReplacement(card);
    if (TestFeature(card, kFeature_Flippable))
        HideFeature_Flippable(card);
    if (TestFeature(card, kFeature_Ammunition))
        HideFeature_Ammunition(card);
    if (TestFeature(card, kFeature_Trashable))
        HideFeature_Trashable(card);
    if (TestFeature(card, kFeature_DurabilityIcon))
        HideFeature_DurabilityIcon(card);
    if (TestFeature(card, kFeature_ItemLevel))
        HideFeature_ItemLevel(card);
    if (TestFeature(card, kFeature_BuffIcons))
        HideFeature_BuffIcons(card);
    if (TestFeature(card, kFeature_TextDescription))
        HideFeature_TextDescription(card);
    if (TestFeature(card, kFeature_StatFields))
        HideFeature_StatFields(card);
    if (TestFeature(card, kFeature_ItemCost))
        HideFeature_ItemCost(card);
    if (TestFeature(card, kFeature_StackCounter))
        HideFeature_StackCounter(card);
    if (TestFeature(card, kFeature_DamageType))
        HideFeature_DamageType(card);
    if (TestFeature(card, kFeature_BuySellUseButton))
        HideFeature_BuySellUseButton(card);
    if (TestFeature(card, kFeature_Customization))
        HideFeature_Customization(card);
    if (TestFeature(card, kFeature_NewIndicator))
        HideFeature_NewIndicator(card);
    if (TestFeature(card, kFeature_EmptySlotLock))
        HideFeature_EmptySlotLock(card);
    if (TestFeature(card, kFeature_UnlockPlayerSlot))
        HideFeature_UnlockPlayerSlot(card);
    BlMemZero(&card->item, sizeof(card->item));
    card->onFlip = nullptr;
    card->onPress = nullptr;
    card->onTrash = nullptr;
    card->pObject = nullptr;
    card->pCustomization = nullptr;
    card->pSprite = nullptr;
    card->pListener = nullptr;
    card->buffIcons[0] = nullptr;
    card->buffIcons[1] = nullptr;
    card->buffIcons[2] = nullptr;
    card->buffIcons[3] = nullptr;
}

// 0024d7ec
template <typename T>
void CardFactory<T>::LockedState(SItemCard* card)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    u32 id = card->pCard->GetUniqueID();
    char text[32];
    if (BlHash(BlGetDeviceLanguage()) == BlHash("en")) {
        const char* format = blSingleton<blStringManager>::Instance()->GetLocalizedString("Lvl %u", 0x81);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), format, card->item.equipment14);
    } else {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", card->item.equipment14);
    }
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("level_required_marker") + id, text,
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(0), 1, __FILE__,
        __LINE__);
    render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("level_required_marker"), font);
    card->pCard->ShowBl2DSprite(BlHash("level_required_marker"), 0);
    card->pCard->ShowBl2DSprite(BlHash("locked_item_icon"), 0);
    FadeCard(card, 0xffffffff, 0.4f);
    card->pCard->ColourBl2DSprite(BlHash("level_required_marker"), 0xffffffff);
    card->pCard->ColourBl2DSprite(BlHash("locked_item_icon"), 0xffffffff);
    card->pCard->ColourBl2DSprite(BlHash("more_info_btn"), 0xffffffff);
    card->pCard->ColourBl2DSprite(BlHash("more_info_btn_down"), 0xffffffff);
    card->pCard->ColourBl2DSprite(BlHash("back_btn"), 0xffffffff);
    card->pCard->ColourBl2DSprite(BlHash("back_btn_down"), 0xffffffff);
    card->pCard->ColourBl2DSprite(BlHash("trash_btn"), 0xffffffff);
    card->pCard->ColourBl2DSprite(BlHash("trash_btn_down"), 0xffffffff);
    HideFeature_ItemLevel(card);
}

// 0024ed04
template <typename T>
void CardFactory<T>::DeactivateState(SItemCard* card)
{
    card->pCard->HideBl2DSprite(BlHash("default_item_marker"));
    card->pCard->HideBl2DSprite(BlHash("beltx"));
    card->pCard->HideBl2DSprite(BlHash("bodyx"));
    card->pCard->HideBl2DSprite(BlHash("headx"));
    card->pCard->HideBl2DSprite(BlHash("mannequin_head"));
    card->pCard->HideBl2DSprite(BlHash("body_girl"));
    card->pCard->HideBl2DSprite(BlHash("body_boy"));
    FadeCard(card, 0xffffffff, 0.0f);
    CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    CustomizationManager::SCustomization* customization = card->pCustomization;
    card->pCard->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash(kCardAnimations[17]), 0);
    if (customization == nullptr) {
        card->pCard->ShowBl2DSprite(BlHash("default_item_marker"), 0);
    } else if (customization->slot == BlHash("accessory_body")) {
        card->pCard->ShowBl2DSprite(BlHash("bodyx"), 0);
        if (character->GetGender() == 2) {
            card->pCard->ShowBl2DSprite(BlHash("body_girl"), 0);
            card->pCard->HideBl2DSprite(BlHash("body_boy"));
        } else {
            card->pCard->HideBl2DSprite(BlHash("body_girl"));
            card->pCard->ShowBl2DSprite(BlHash("body_boy"), 0);
        }
    } else if (customization->slot == BlHash("accessory_belt")) {
        card->pCard->ShowBl2DSprite(BlHash("beltx"), 0);
    } else if (customization->slot == BlHash("accessory_head")) {
        card->pCard->ShowBl2DSprite(BlHash("headx"), 0);
        card->pCard->ShowBl2DSprite(BlHash("mannequin_head"), 0);
    }
}

// 0021cb04 (CustomizationState only)
template <typename T>
void CardFactory<T>::UpdateCust(SItemCard* card, CustomizationManager::SCustomization* customization)
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    CustomizationManager::SCustomization* base = customization->pBase;
    if (base == nullptr || customization->slot != BlHash("hair"))
        return;
    for (u32 i = 0; i < base->partCount; i++) {
        CustomizationManager::SPartInfo info = customizations->GetPartInfo(&base->parts[i]);
        blSceneObject* part = render->GetBl2DSpriteSceneObject(card->pCard->GetUniqueID(), info.sprite);
        if (part != nullptr && info.colouring == 1)
            customizations->ColourPart(part, info, character, base->slot);
    }
}

// 0024dab8
template <typename T>
void CardFactory<T>::BrokenState(SItemCard* card)
{
    u32 colour = kCardColour_RedDurabilityText;
    card->pCard->ColourBl2DSprite(BlHash("buff_1_marker"), colour);
    card->pCard->ColourBl2DSprite(BlHash("buff_2_marker"), colour);
    card->pCard->ColourBl2DSprite(BlHash("buff_3_marker"), colour);
    card->pCard->ColourBl2DSprite(BlHash("buff_4_marker"), colour);
    for (u32 i = 0; i < 4; i++) {
        if (card->buffIcons[i] != nullptr)
            card->buffIcons[i]->SetColour(colour, 0xffffffff);
    }
    static const char* const kStats[] = {
        "health_1", "health_2", "health_3", "health_4", "attack_1", "attack_2", "attack_3", "attack_4",
        "energy_1", "energy_2", "energy_3", "energy_4", "luck_1", "luck_2", "luck_3", "luck_4",
        "amount_marker_1", "amount_marker_2", "amount_marker_3", "amount_marker_4",
    };
    for (const char* name : kStats)
        card->pCard->ColourBl2DSprite(BlHash(name), colour);
    static const char* const kBackgrounds[] = {"stats_bg_1", "stats_bg_2", "stats_bg_3", "stats_bg_4"};
    for (const char* name : kBackgrounds) {
        u32 tinted = BlColour_Modulate(card->pCard->GetBl2DSpriteColour(BlHash(name)), BlColour_FromHexString("BB3333"));
        card->pCard->ColourBl2DSprite(BlHash(name), tinted);
    }
    card->pCard->ColourBl2DSprite(BlHash("ammunition_amount_marker"), colour);
    card->pCard->ColourBl2DSprite(BlHash("default_item_marker"), colour);
    card->pSprite->SetColour(colour, 0xffffffff);
}

// 0024e0b0
template <typename T>
void CardFactory<T>::EventRewardState(SItemCard* card)
{
    // the original hides each sprite with its own call, in this order
    static const char* const kSprites[] = {
        "ammo_amount_bg", "ammo_amount_text", "ammunition_amount_marker", "ammunition_bar", "ammunition_bar_bg",
        "ammunition_bg", "ammunition_icon_marker", "amount_marker_v1", "amount_marker_v2_1", "amount_marker_v2_2",
        "amount_marker_v3_1", "amount_marker_v3_2", "amount_marker_v3_3", "amount_marker_v4_1",
        "amount_marker_v4_2", "amount_marker_v4_3", "amount_marker_v4_4", "attack_icon", "attack_v1", "attack_v2_1",
        "attack_v2_2", "attack_v3_1", "attack_v3_2", "attack_v3_3", "attack_v4_1", "attack_v4_2", "attack_v4_3",
        "attack_v4_4", "back_btn", "back_btn_down", "base_damage_marker", "broken_front", "buff_1_marker",
        "buff_2_marker", "buff_3_marker", "buff_4_marker", "buy_sell_btn_marker", "card", "cash_amount_text_centre",
        "cash_amount_text_right", "cash_centre", "cash_right", "durability_amount_marker", "empty_item_slot_icon_2",
        "energy_v1", "energy_v2_1", "energy_v2_2", "energy_v3_1", "energy_v3_2", "energy_v3_3", "energy_v4_1",
        "energy_v4_2", "energy_v4_3", "energy_v4_4", "equipped_item_a", "equipped_item_b", "equipped_item_corner",
        "explosive_symbol", "quantity_text", "gold_amount_text_centre", "gold_amount_text_left",
        "gold_skull_centre", "gold_skull_left", "green_durability", "health_v1", "health_v2_1", "health_v2_2",
        "health_v3_1", "health_v3_2", "health_v3_3", "health_v4_1", "health_v4_2", "health_v4_3", "health_v4_4",
        "item_health_bar", "item_health_bar_back", "item_select_glow", "level_required_marker", "level_text",
        "locked_item_icon", "locked_slot_icon", "locked_slot_price", "luck_v1", "luck_v2_1", "luck_v2_2",
        "luck_v3_1", "luck_v3_2", "luck_v3_3", "luck_v4_1", "luck_v4_2", "luck_v4_3", "luck_v4_4", "more_info_btn",
        "more_info_btn_down", "ranged_icon", "red_durability", "second_equipment_icon", "second_equipment_icon_2",
        "second_weapon_icon", "second_weapon_icon_2", "stars_anim_marker", "tag", "text_description", "trash_btn",
        "trash_btn_down", "unarmed_icon", "unlock_btn", "unlock_btn_down", "yellow_durability",
        "yellow_durability_front", "cash_left", "gold_cash_text_marker"
    };
    for (const char* name : kSprites)
        card->pCard->HideBl2DSprite(BlHash(name));
}

// 0024bb58
template <typename T>
void CardFactory<T>::UpdateFeature(SItemCard* card, u32 feature)
{
    EquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(card->pObject->GetComponent(kEquipmentComponent_Name));
    if (equipment == nullptr)
        return;
    if (feature == kFeature_DurabilityIcon) {
        card->pCard->HideBl2DSprite(BlHash("red_durability"));
        card->pCard->HideBl2DSprite(BlHash("broken_front"));
        card->pCard->HideBl2DSprite(BlHash("green_durability"));
        card->pCard->HideBl2DSprite(BlHash("yellow_durability"));
        card->pCard->HideBl2DSprite(BlHash("yellow_durability_front"));
        card->item.equipment04 = static_cast<u32>(equipment->GetAttributes()->unknown04);
        card->item.equipment08 = static_cast<u32>(equipment->GetAttributes()->unknown08);
        blRenderManager* render = blSingleton<blRenderManager>::Instance();
        u32 frontColour = 0xffffffff;
        u32 textColour = 0xffffffff;
        u32 backColour;
        card->pCard->HideBl2DSprite(BlHash("item_health_bar_back"));
        card->pCard->HideBl2DSprite(BlHash("item_health_bar"));
        f32 ratio = card->item.equipment08 == 0
            ? 0.0f
            : static_cast<f32>(card->item.equipment04) / static_cast<f32>(card->item.equipment08);
        if (ratio > 1.0f)
            ratio = 1.0f;
        if (ratio >= 0.6666667f) {
            card->pCard->ShowBl2DSprite(BlHash("green_durability"), 0);
            card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
            card->pCard->ShowBl2DSprite(BlHash("item_health_bar"), 0);
            backColour = kCardColour_GreenDurabilityBar_Back;
            frontColour = kCardColour_GreenDurabilityBar_Front;
        } else if (static_cast<f64>(ratio) >= 0.2) {
            card->pCard->ShowBl2DSprite(BlHash("yellow_durability"), 0);
            card->pCard->ShowBl2DSprite(BlHash("yellow_durability_front"), 0);
            card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
            card->pCard->ShowBl2DSprite(BlHash("item_health_bar"), 0);
            backColour = kCardColour_YellowDurabilityBar_Back;
            frontColour = kCardColour_YellowDurabilityBar_Front;
        } else {
            card->pCard->ShowBl2DSprite(BlHash("red_durability"), 0);
            card->pCard->ShowBl2DSprite(BlHash("broken_front"), 0);
            card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
            card->pCard->HideBl2DSprite(BlHash("item_health_bar"));
            textColour = kCardColour_RedDurabilityText;
            backColour = kCardColour_RedDurabilityBar_Back;
        }
        card->pCard->ColourBl2DSprite(BlHash("ammunition_amount_marker"), textColour);
        card->pCard->ColourBl2DSprite(BlHash("default_item_marker"), textColour);
        if (card->pSprite != nullptr && L_IsWeapon(card->pObject))
            card->pSprite->SetColour(textColour, 0xffffffff);
        card->pCard->ColourBl2DSprite(BlHash("item_health_bar_back"), backColour);
        card->pCard->ColourBl2DSprite(BlHash("item_health_bar"), frontColour);
        u32 marker = BlHash("durability_amount_marker");
        // the text is printed but never set on the marker (faithful)
        char text[32];
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", card->item.equipment04, card->item.equipment08);
        blSceneObject* font = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
            card->pCard->GetUniqueID(), BlHash("durability_amount_marker"));
        font->SetAnchor(static_cast<bl2DAnchor>(4));
        render->RegisterBl2DSpriteReplacement(card->pCard, marker, font);
        card->pDurabilityBar->SetWidth(ratio * 98.0f);
        card->pDurabilityBar->SetColour(frontColour, 0xffffffff);
        card->pDurabilityBar->SetAnchor(static_cast<bl2DAnchor>(3));
        render->RegisterBl2DSpriteReplacement(card->pCard, BlHash("item_health_bar"), card->pDurabilityBar);
        card->pCard->ShowBl2DSprite(BlHash("durability_amount_marker"), 0);
        card->pCard->ShowBl2DSprite(BlHash("item_health_bar_back"), 0);
        card->pCard->ShowBl2DSprite(BlHash("item_health_bar"), 0);
        if (BlFloatEqu(ratio, 0.0f, 0.1f))
            card->pCard->HideBl2DSprite(BlHash("item_health_bar"));
    } else if (feature == kFeature_RepairCost) {
        card->item.equipment04 = static_cast<u32>(equipment->GetAttributes()->unknown04);
        card->item.equipment08 = static_cast<u32>(equipment->GetAttributes()->unknown08);
        u32 percent = static_cast<u32>(
            static_cast<f32>(card->item.equipment04) / static_cast<f32>(card->item.equipment08) * 100.0f);
        char percentText[32];
        BlStrPrintf(__FILE__, __LINE__, percentText, sizeof(percentText), "%u%%%% ", percent);
        blSceneObject* gold = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
            card->pCard->GetUniqueID(), BlHash("gold_amount_text_left"));
        if (percent > 66)
            gold->SetColour(kCardColour_GreenDurabilityText, 0xffffffff);
        else if (percent > 20)
            gold->SetColour(kCardColour_YellowDurabilityText, 0xffffffff);
        else
            gold->SetColour(kCardColour_RedDurabilityText, 0xffffffff);
        gold->SetText(percentText, 0x20, __FILE__, __LINE__);
        blSceneObject* durability = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
            card->pCard->GetUniqueID(), BlHash("durability_amount_marker"));
        char text[32];
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", card->item.equipment04, card->item.equipment08);
        durability->SetText(text, 0x20, __FILE__, __LINE__);
    }
}
