// the workshop state (state_workshop.cpp): repair, salvage and upgrade of items.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_mutablearray.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"
#include "card_factory.h"
#include "state_inventory.h"

class blCarousel;
class blEvent;
class blLevelObject;
class Inventory;

// ARM layout: vptr at 0, the virtual blGameState base after the members.
class WorkshopState : public virtual blGameState, public blSingleton<WorkshopState> {
public:
    typedef CardFactory<WorkshopState> Factory;
    // the open tab: 0 repair, 1 salvage, 2 upgrade.
    enum EWorkshop_Mode { kMode_Repair = 0, kMode_Salvage = 1, kMode_Upgrade = 2 };

    // a list of cards. ARM size 0x3104.
    struct SCardList {
        u32 count;                                     // 0x0000
        blGuardedArray<Factory::SItemCard, 64> cards; // 0x0004
    };

    WorkshopState();
    ~WorkshopState();
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    int HandleBackKey() override;

    // callers pass the mode as an int
    void ChangeMode(u32 mode);
    void CreatePanels();
    void PrepareScene();
    void SetUpCarousel();
    void OnTouchRepairTab(blEvent* event);
    void OnTouchSalvageTab(blEvent* event);
    void OnTouchUpgradeTab(blEvent* event);
    void OnTouchRepair(blEvent* event);
    void OpenInAppStore(blEvent* event);
    void OnConfirmRepair(blEvent* event);
    void OnTouchSalvage(blEvent* event);
    void OnTouchUpgrade(blEvent* event);
    void OnActionComplete(blEvent* event);
    void OnTouchClose(blEvent* event);
    void ProcessMode();
    void UpdatePanel();
    void InvCarouselItemSelected(blEvent* event);
    void AddCarouselItemCard(Factory::SItemCard* card, blCarousel* carousel, blLevelObject* item);
    void ItemSelected_TestValid(blEvent* event);
    void ItemSelected_Up(blEvent* event);
    void ItemSelected_Down(blEvent* event);
    void ProcessInventoryTouch(blEvent* event);
    void FlipCard_First(blEvent* event);
    void DeselectPreviousSelection(blCarousel* carousel);
    void SetUpConfirmationButton(blSceneObject* card, EWorkshop_Mode mode);
    void FlipCard_Second(blEvent* event);
    void FlipCard_Final(blEvent* event);
    void CleanupCarouselCards(blCarousel* carousel);
    void ClearCurrentOptions();
    void DisplayOptionsForTab();
    void HighlightSelections();
    void ConfigureCardHighlight(blSceneObject* card, u32 kind);
    void TrashButton(blEvent* event);
    void InfoButton(blEvent* event);
    void BackButton(blEvent* event);
    void TrashItem(blEvent* event);

    blSceneObject* m_pScene;          // 0x0004: workshop_screen.bl2d
    blCarousel* m_pCarousel;          // 0x0008
    Factory::SItemCard* m_pEquipIcon; // 0x000c: the selected equipment's card on the panel
    // the repair panel texts (zeroed as a pair)
    blSceneObject* m_pRepairCost;       // 0x0010
    blSceneObject* m_pRepairDurability; // 0x0014
    // the salvage panel texts (zeroed as a pair)
    blSceneObject* m_pSalvageReturn;    // 0x0018
    blSceneObject* m_pSalvagePremiumReturn; // 0x001c
    u32 m_mode;                       // 0x0020: EWorkshop_Mode
    u32 m_unknown24;                  // 0x0024: cleared by ItemSelected_TestValid on the info and back buttons
    u32 m_unknown28;                  // 0x0028
    u32 m_unknown2C;                  // 0x002c
    blLevelObject* m_pSelectedItem;   // 0x0030: the item of the selected card
    blSceneObject* m_pSelectedCard;   // 0x0034: the card touched down
    blSceneObject* m_pFlippedCard;    // 0x0038: the card turned to its back
    u32 m_flipping;                   // 0x003c: a card flip is running
    u32 m_flippedAnimation;           // 0x0040: the front animation of the flipped card
    InventoryState::SItemList m_items; // 0x0044: the items of the open tab
    SCardList m_cards;                // 0x0148
    blMutableArray<InventoryState::SCardSelection> m_selections; // 0x324c
    u32 m_unknown3258;                // 0x3258: set by InvCarouselItemSelected
};

