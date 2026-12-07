// the inventory state (state_inventory.cpp): the inventory and merchant screens.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_mutablearray.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"
#include "card_factory.h"

class blCarousel;
class blEvent;
class blLevelObject;
class DMerchant;
class Inventory;

// ARM layout: vptr at 0, the virtual blGameState base after the members.
class InventoryState : public virtual blGameState, public blSingleton<InventoryState> {
public:
    typedef CardFactory<InventoryState> Factory;
    // 001810d0
    void SetTargetTab(u32 tab) { m_targetTab = tab; }

    // a list of cards. ARM size 0x3104.
    struct SCardList {
        u32 count;                                     // 0x0000
        blGuardedArray<Factory::SItemCard, 64> cards; // 0x0004
    };
    // a flipped card and the animation to restore. ARM size 8.
    struct SCardFlipped {
        blSceneObject* card; // 0x0
        u32 animation;       // 0x4
    };
    // a list of items. ARM size 0x104.
    struct SItemList {
        u32 count;                                // 0x000
        blGuardedArray<blLevelObject*, 64> items; // 0x004
    };
    // an equipped item to highlight and its slot (0 or 1). ARM size 8.
    struct SCardSelection {
        blLevelObject* pItem; // 0x0
        u32 slot;             // 0x4
    };

    static const char* kCardAnimationFrames[17]; // 003fe9cc
    static u32 kConfirmButtonColour_Buy;     // 0040fb6c
    static u32 kConfirmButtonColour_Sell;    // 0040fb70
    static u32 kConfirmButtonColour_Use;     // 0040fb74
    static u32 kColour_WeaponA;              // 0040fb78
    static u32 kColour_WeaponB;              // 0040fb7c
    static u32 kColour_EquipmentA;           // 0040fb80
    static u32 kColour_EquipmentB;
    static u32 kTabName_WeaponA;
    static u32 kTabName_EquipmentA;
    static u32 kTabName_Consumables;
    static u32 kTabName_WeaponA_Up;
    static u32 kTabName_EquipmentA_Up;
    static u32 kTabName_Consumables_Up;
    static u32 kTabName_MerchantWeapon;
    static u32 kTabName_MerchantEquipment;
    static u32 kTabName_MerchantConsumables;
    static u32 kTabName_Weapons;
    static u32 kTabName_Weapons_Up;
    static u32 kTabName_Equipment;
    static u32 kTabName_Equipment_Up;
    static u32 kShopCrop_Marker;
    static u32 kShopCenter_Marker;
    static u32 kInventoryCrop_Marker;
    static u32 kInventoryCenter_Marker;
    static const f32 kCarousel_VerticalHeightAdjustment;

    InventoryState();
    ~InventoryState();
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    int HandleBackKey() override;

    void SetMerchant(DMerchant* merchant, int unknown);
    u32 GetActiveTabMetatype();
    void CloseEvent(blEvent* event);
    void DummyCallback(blEvent* event);
    void SpriteTouchDown(blEvent* event);
    void DenyUnlockEquipmentSlot(blEvent* event);
    void FlipCard_Final(blEvent* event);
    static int SelectingDisabledItem(blLevelObject* object);
    void Customize(blEvent* event);
    void Stats(blEvent* event);
    void IdentifyScaleEffect(blEvent* event);
    void IdentifyScaleFinished(blEvent* event);
    void OnObjectRefDestroyed(blEvent* event);
    void CarouselScrolled(blEvent* event);
    void ShopCarouselItemSelected(blEvent* event);
    void InvCarouselItemSelected(blEvent* event);
    void ProcessMerchantTouch(blEvent* event);
    void ProcessInventoryTouch(blEvent* event);
    void HighlightSelections();
    Factory::SItemCard* FindItemCard(blSceneObject* card);
    void TrashItem(blEvent* event);
    void OnCardDestroyed(blEvent* event);
    void SwitchToTab(u32 tab, int force);
    void InfoButton(blEvent* event);
    void RestoreCarousels(blEvent* event);
    void EquipItem(blEvent* event);
    void BackButton(blEvent* event);
    void FlipCard_First(blEvent* event);
    void ItemSelected_Down(blEvent* event);
    void ItemSelected_Up(blEvent* event);
    bool CheckItemListForUnseen(u32 metatype, Inventory* inventory);
    void PreselectItems(blCarousel* carousel);
    void DeselectPreviousSelection(blCarousel* carousel);
    u32 GetColourForCurrentTab(u32 kind);
    void ApplyNewEquipmentStatsAndClose(blEvent* event);
    void UseItem(blEvent* event);
    void HandleAddButton(int disable);
    void ConfirmUnlockEquipmentSlot(blEvent* event);
    void SpriteTouchUp(blEvent* event);
    void CleanupCarouselCards(blCarousel* carousel);
    void ClearMerchantOptions();
    void ClearCurrentOptions();
    void ConfigureCardHighlight(blSceneObject* card, u32 kind);
    void RegisterTouchEvents();
    void AddCarouselItemCard(Factory::SItemCard* card, blCarousel* carousel, blLevelObject* item, u32 unknown);
    void SetFacing(blEvent* event);
    void SellItem(blEvent* event);
    void UnEquipItem(blEvent* event);
    void Confirm_SellItem(blEvent* event);
    void Confirm_EquipItem(blEvent* event);
    void Confirm_UnEquipItem(blEvent* event);
    void Confirm_UseItem(blEvent* event);
    void TweenCardToCorner(blSceneObject* card, u32 sprite);
    void LoadResources();
    void SetUpConfirmationButton(blSceneObject* card, u32 kind);
    void ConfirmButton(blEvent* event);
    void UpdateCountDown(blEvent* event);
    void ConfirmSlotPurchase(blEvent* event);
    void RefreshTab(blEvent* event);
    void CleanUpItemCard(blSceneObject* card);
    void OnSwitchMerchantTab(blEvent* event);
    void FlipCard_Second(blEvent* event);
    void UnregisterTouchEvents();
    void ColourMerchantShop(u32 name);
    void InitializeScenes();
    void CreateCarousels();
    void PurchaseItem(blEvent* event);
    void Confirm_PurchaseItem(blEvent* event);
    void TrashButton(blEvent* event);
    void UpdateSectionText();
    void DisplayOptionsForTab(u32 tab);
    void UnlockInventorySlotPrompt(blEvent* event);
    void UnlockEquipmentPrompt(blEvent* event);
    void BuildItemList(u32 metatype, Inventory* inventory, SItemList* list, int all);

    int m_merchantUnknown;            // 0x0004: SetMerchant's second argument
    SItemList m_items8;               // 0x0008 (names invented)
    SItemList m_items10C;             // 0x010c
    SCardList m_inventoryCards;       // 0x0210 (names invented)
    SCardList m_merchantCards;        // 0x3314
    DMerchant* m_pMerchant;           // 0x6418
    u32 m_unknown641C;                // 0x641c
    blCarousel* m_pCarousel6420;      // 0x6420
    blCarousel* m_pCarousel6424;      // 0x6424
    u32 m_activeTabMetatype;          // 0x6428
    u32 m_merchantTab;                // 0x642c: passed to OnSwitchMerchantTab (name invented)
    u32 m_tab;                        // 0x6430: the current tab, 5 at construction
    int m_flippedCount;               // 0x6434
    blGuardedArray<SCardFlipped, 64> m_flipped; // 0x6438
    u32 m_unknown6638;                // 0x6638: SetUpConfirmationButton's second argument
    u32 m_playerFlipped;              // 0x663c: SetFacing flipped the player (names invented)
    u32 m_merchantFlipped;            // 0x6640
    blGameObject* m_pSelected;        // 0x6644: the card touched down
    blLevelObject* m_pSelectedItem;   // 0x6648: the item of the selected card
    blSceneObject* m_pItemCard;       // 0x664c: the open item card (name invented)
    blSceneObject* m_pSectionText;         // 0x6650 (names invented)
    blSceneObject* m_pMerchantSectionText; // 0x6654
    blSceneObject* m_pSlotCounterText;     // 0x6658
    blSceneObject* m_pSlotTotalText;       // 0x665c
    blSceneObject* m_pCountDownText;  // 0x6660: the merchant restock count down (name invented)
    blSceneObject* m_pNotification;   // 0x6664: notification_bounce.bl2d
    blMutableArray<SCardSelection> m_selections; // 0x6668
    u32 m_unlockSlot;                 // 0x6674: the equipment slot UnlockEquipmentPrompt offers (name invented)
    u32 m_slotCostType;               // 0x6678: the equipment slot price (names invented)
    u32 m_slotCostAmount;             // 0x667c
    u32 m_targetTab;                  // 0x6680: the tab to open on
    u32 m_unknown6684;                // 0x6684
    u32 m_unknown6688;                // 0x6688
    u32 m_unknown668C;                // 0x668c
    u32 m_flipping;                   // 0x6690: a card flip is running
    u32 m_unknown6694;                // 0x6694: 1 at construction
    u32 m_unknown6698;                // 0x6698
    u32 m_cardsPerColumn;             // 0x669c: cards stacked in one carousel item (name invented)
    u32 m_maxHealth;                  // 0x66a0: the player's max health at Init (name invented)
    u32 m_unknown66A4;                // 0x66a4: an energy bound (ApplyNewEquipmentStatsAndClose)
    blLevelObject* m_pIdentifyItem;   // 0x66a8: the item ConfirmButton identified, cleared when the identify tween starts
    u8 m_pad66AC[0x10];
    blGuardedArray<blSceneObject*, 3> m_scenes; // 0x66bc
    u32 m_unknown66C8;                // 0x66c8: Cleanup resets the player facing when set
};
