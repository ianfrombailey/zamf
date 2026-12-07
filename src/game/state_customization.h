// the customization (wardrobe) state (state_customization.cpp).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"
#include "card_factory.h"
#include "character_base.h"
#include "customization_manager.h"

class blCarousel;
class blEvent;
class blSceneObject;

class CustomizationState : public virtual blGameState, public blSingleton<CustomizationState> {
public:
    typedef CardFactory<CustomizationState> Factory;

    // a flipped card and the animation to restore. ARM size 8.
    struct SCardFlipped {
        blSceneObject* card; // 0x0
        u32 animation;       // 0x4
    };
    // the shown cards. ARM size 0x6204.
    struct SCardList {
        u32 count;                                      // 0x0000
        blGuardedArray<Factory::SItemCard, 128> cards; // 0x0004
    };
    // a carousel entry's customization and its card. ARM size 8.
    struct SCustomizationPair {
        blSceneObject* pCard;                                // 0x0
        CustomizationManager::SCustomization* pCustomization; // 0x4
    };

    static u32 kConfirmButtonColour_Buy;  // 0040f684
    static u32 kCharacter_Marker;         // 0040f688
    static u32 kItemBox_Marker;           // 0040f68c
    static u32 kColourBox_Marker;         // 0040f690
    static u32 kSkinColourBox_Marker;     // 0040f694
    static u32 kHairColourBox_Marker;     // 0040f698
    static u32 kEyeColourBox_Marker;      // 0040f69c
    static u32 kTabName_Shirts;           // 0040f6a0
    static u32 kTabName_Shirts_Up;
    static u32 kTabName_Pants;
    static u32 kTabName_Pants_Up;
    static u32 kTabName_Shoes;
    static u32 kTabName_Shoes_Up;
    static u32 kTabName_Hair;
    static u32 kTabName_Hair_Up;
    static u32 kTabName_Face;
    static u32 kTabName_Face_Up;
    static u32 kTabNotification_Shirts;   // 0040f6c8
    static u32 kTabNotification_Pants;
    static u32 kTabNotification_Shoes;
    static u32 kTabNotification_Hair;
    static u32 kTabNotification_Face;
    static u32 kColour_Customization;     // 0040f6dc
    static u32 AnimStateHash[16];         // 0040f6e0: the colour menu animations, by anim state
    static const char* kResourceNames[4]; // 003fe934
    static const char* kColourModulation_Hair; // 003fe928
    static const char* kColourModulation_Skin;
    static const char* kColourModulation_Eyes;

    CustomizationState();
    ~CustomizationState();
    void RegisterTouchEvents();
    void LoadResources();
    void Init() override;
    void OnShowMOTD(blEvent* event);
    void OnOpenIAPCash(blEvent* event);
    void OnOpenIAPGold(blEvent* event);
    void Cleanup() override;
    void Resume() override;
    void Pause() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    void CloseEvent(blEvent* event);
    void TouchUp(blEvent* event);
    void TouchDown(blEvent* event);
    void SwitchToTab(u32 tab, int unknown);
    void HandleAnimTransitions(blEvent* event);
    void UpdateCurrentAnim(blEvent* event);
    void CleanUpCurrentOptions();
    void DisplayCarouselOptions(u32 tab, u32 selected);
    void Close(int play);
    void TouchTab(blEvent* event);
    void TouchSpriteDown(blEvent* event);
    void TouchSpriteUp(blEvent* event);
    void OnCardDestroyed(blEvent* event);
    void FlipCard_First(blEvent* event);
    void FlipCard_Second(blEvent* event);
    void FlipCard_Final(blEvent* event);
    void CarouselColourSelected(blEvent* event);
    void CarouselItemSelected(blEvent* event);
    void ProcessCustomizationTouch(blEvent* event);
    void HighlightCustomizationOptions();
    void UpdateColourOption(u32 kind, u32 index);
    void CheckCustomization();
    void SelectCustomization(u32 slot, u32 part, u32 id);
    void ItemSelected(blEvent* event);
    void ColourSelected(blEvent* event);
    void AddColoursToCarousel(u32 kind, blCarousel* carousel);
    void AddItemsToCarousel();
    void InventoryButton(blEvent* event);
    void StatsButton(blEvent* event);
    void DeselectPreviousSelection();
    void SetUpConfirmationButton(blSceneObject* object);
    void PurchaseCustomization(blEvent* event);
    void ComputeNewItems();
    void DummyCallback(blEvent* event);
    int HandleBackKey() override;

    u32 m_flippedCount;                          // 0x0004
    blGuardedArray<SCardFlipped, 128> m_flipped; // 0x0008
    blSceneObject* m_pTitle;                     // 0x040c
    u32 m_selectedColour;                        // 0x0410
    u32 m_selectedItem;                          // 0x0414: index into m_pList
    int m_touchedColour;                         // 0x0418
    u32 m_animState;                             // 0x041c: index into AnimStateHash
    u32 m_targetAnimState;                       // 0x0420
    u32 m_unknown424;                            // 0x0424
    u32 m_tab;                                   // 0x0428
    u32 m_unknown42C;                            // 0x042c
    u32 m_confirming;                            // 0x0430: the selected item was tapped once
    SCardList m_cards;                           // 0x0434
    blGuardedArray<u32, 5> m_unknown6638;        // 0x6638
    u32 m_unknown664C;                           // 0x664c
    blSceneObject* m_pSelectedCard;              // 0x6650
    blSceneObject* m_pPreviousCard;              // 0x6654
    blGuardedArray<blSceneObject*, 4> m_scenes;  // 0x6658: kResourceNames
    blCarousel* m_pItems;                        // 0x6668
    blCarousel* m_pHairColours;                  // 0x666c
    blCarousel* m_pSkinColours;                  // 0x6670
    blCarousel* m_pEyeColours;                   // 0x6674
    CustomizationManager::SCustomizationList* m_pList; // 0x6678
    blGuardedArray<SCustomizationPair, 300> m_pairs; // 0x667c
    u32 m_pairCount;                             // 0x6fdc
    blGuardedArray<int, 5> m_newCounts;          // 0x6fe0: new customizations per tab
    CharacterBase::SCustomization m_original;    // 0x6ff4: the look when the state opened
    u32 m_playerFlipped;                         // 0x7068
};
