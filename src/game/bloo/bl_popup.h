// the game's popup dialog (bl_popup.cpp): one scene built at Init, filled from a queue of PopUpInformation. ARM
// size 0x3ed8; only the members used so far are declared, with their arm offsets.
#pragma once

#include "bl_callbackwrapper.h"
#include "bl_guardedarray.h"
#include "bl_queue.h"
#include "bl_singleton.h"

class blSceneObject;

class blPopup : public blSingleton<blPopup> {
public:
    enum EPopUpType {
        kPopUpTypeOK,
    };

    // what one popup shows and calls back. ARM size 0x608 (the callback wrappers are 0xc there).
    struct PopUpInformation {
        PopUpInformation();
        PopUpInformation(const PopUpInformation& other) = default;
        ~PopUpInformation();

        EPopUpType type;            // 0x000: set by ShowPopup
        uintptr_t unknown4;         // 0x004: the item for types 5 to 10, which show nothing while it is 0
        blSceneObject* pItem;       // 0x008: the event reward popup's item
        u32 currency1;              // 0x00c: hash of energy, gold or cash
        u32 currency2;              // 0x010
        int cost1;                  // 0x014
        int cost2;                  // 0x018
        char title[0x80];           // 0x01c
        char text[0x204];           // 0x09c
        char option1Text[0x80];     // 0x2a0
        char option2Text[0x80];     // 0x320
        u32 bonusAttack;            // 0x3a0
        u32 bonusHealth;            // 0x3a4
        u32 bonusLuck;              // 0x3a8
        u32 bonusEnergy;            // 0x3ac
        u32 unknown3B0;             // 0x3b0
        u32 unknown3B4;             // 0x3b4
        u32 unknown3B8;             // 0x3b8
        u32 unknown3BC;             // 0x3bc
        blCallbackWrapper option1Callback; // 0x3c0
        blCallbackWrapper option2Callback; // 0x3cc
        blCallbackWrapper option3Callback; // 0x3d8
        blCallbackWrapper closeCallback;   // 0x3e4
        void* pOption1Data;         // 0x3f0
        void* pOption2Data;         // 0x3f4
        void* pOption3Data;         // 0x3f8
        void* pCloseData;           // 0x3fc
        char* pTextBuffer;          // 0x400: popup type 0x15 copies the text field here
        u32 flagColour;             // 0x404: event reward popup
        u32 largeCurrencySprite;    // 0x408
        u32 smallCurrencySprite;    // 0x40c
        u32 secondsToReward;        // 0x410: daily reward popup
        int firstLogin;             // 0x414
        int canCollect;             // 0x418
        char newsTitle[0x80];       // 0x41c
        char newsText[0x100];       // 0x49c
        char rewardText[3][0x20];   // 0x59c
        blSceneObject* pRewardIcons[3]; // 0x5fc
    };

    blPopup();
    ~blPopup();

    void ShowDebugPopup(const char* title, const char* text);
    void ShowPopup(EPopUpType type, const PopUpInformation* info);
    void QueuePopup(PopUpInformation* info);
    void ClearPopupQueue();
    int IsActive();
    void HidePopup();
    void Update();
    void TearDown();
    void ClearDailyRewardIcons();
    void OnClosePressed(blEvent* event);
    void OnOption1Pressed(blEvent* event);
    void OnOption2Pressed(blEvent* event);
    void OnOption3Pressed(blEvent* event);
    void OnAnimationEnd(blEvent* event);
    void TweenPhase2(blEvent* event);
    void OnGameExitConfirm(blEvent* event);
    void KeyboardInputChanged(blEvent* event);
    void* GetTeamInfoPtr();
    void EnableSkillButtons();
    void _AddLvlInfo(const PopUpInformation* info);
    void _AddStatInfo(const PopUpInformation* info);
    void _AddCostInfo(const PopUpInformation* info, u32 costs, const char* label);
    void Init(const char* scene, const char* unused, u32 unknown, u32 atlas, u32 titleFont, u32 font, u32 unused2,
        u32 fontMaterial, u32 batch);
    void OnButtonTouched(blEvent* event);
    void OnSkillSelect(blEvent* event);
    void KeyboardDismissed(blEvent* event);
    void TeamNameKeyboardDismissed(blEvent* event);
    void TeamPermissionSwitch(blEvent* event);
    void SetupTeamCreationPopupElements(u32 spriteMaterial, u32 spriteAtlas, u32 titleFont, u32 font,
        u32 fontMaterial);
    int HandleBackKey(int askToQuit);

    // the skill point popup's state (pointed to by the popup's option 1 data).
    struct LevelUpInformation {
        void Update();

        u32 attack;        // 0x00
        u32 health;        // 0x04
        u32 luck;          // 0x08
        u32 energy;        // 0x0c
        u32 maxLevel;      // 0x10: a stat at this level greys its button
        u32 unknown14;     // 0x14
        u32 cost;          // 0x18: gold, shown with the gold icon
        int unknown1C;     // 0x1c: skill points left; none greys every button
    };
    void UpdateSkillPoints(LevelUpInformation* info);
    void ProcessQueuedPopup(EPopUpType type, PopUpInformation* info);
    void OnTeamNameFieldFocused(blEvent* event);
    void TeamIconOptionSwitch(blEvent* event);

    // 000c7984 (inline in bl_popup.h)
    void ShowOKPopup(const char* title, const char* text)
    {
        PopUpInformation info;
        L_BlStrCpy(info.title, title, 0x80, __FILE__, 0x197);
        L_BlStrCpy(info.text, text, 0x204, __FILE__, 0x198);
        ShowPopup(kPopUpTypeOK, &info);
    }

    // 001aac8c (inline in bl_popup.h): popup type 0x16.
    void ShowMissionPopup(const char* title, const char* text)
    {
        PopUpInformation info;
        L_BlStrCpy(info.title, title, 0x80, __FILE__, 399);
        L_BlStrCpy(info.text, text, 0x204, __FILE__, 400);
        ShowPopup(static_cast<EPopUpType>(0x16), &info);
    }

    // instances: 000e57fc (blPopup), 000dac44 (blNetworkManager), one per listener class.
    template <class T>
    static void SetOption1Callback(PopUpInformation* info, T* object, void (T::*method)(blEvent*), void* data)
    {
        blCallbackWrapper callback;
        callback.Bind(object, method);
        info->option1Callback = callback;
        info->pOption1Data = data;
    }

    // instances: 000fa99c (blooDailyRewardController), one per listener class.
    template <class T>
    static void SetOption2Callback(PopUpInformation* info, T* object, void (T::*method)(blEvent*), void* data)
    {
        blCallbackWrapper callback;
        callback.Bind(object, method);
        info->option2Callback = callback;
        info->pOption2Data = data;
    }

    // instances: 001c69b4 (EpisodeManager), one per listener class.
    template <class T>
    static void SetOption3Callback(PopUpInformation* info, T* object, void (T::*method)(blEvent*), void* data)
    {
        blCallbackWrapper callback;
        callback.Bind(object, method);
        info->option3Callback = callback;
        info->pOption3Data = data;
    }

    // instances: 000faa08 (blooDailyRewardController), one per listener class.
    template <class T>
    static void SetCloseCallback(PopUpInformation* info, T* object, void (T::*method)(blEvent*), void* data)
    {
        blCallbackWrapper callback;
        callback.Bind(object, method);
        info->closeCallback = callback;
        info->pCloseData = data;
    }

    // the team picker's choices (bl_popup.cpp static data; the colours are set by its static init 000e5a54).
    static u32 kTeamColours[10];
    static const char* kTeamFGIcons[10];
    static const char* kTeamBGIcons[10];

    blSceneObject* m_pPopup;                          // 0x000: the popup's root object
    u32 m_popupId;                                    // 0x004
    blSceneObject* m_pCashCost;                      // 0x008: button 1's price
    blSceneObject* m_pGoldCost;                      // 0x00c: button 2's price
    blSceneObject* m_pEnergyCost;                    // 0x010: button 3's price
    blSceneObject* m_pButton1Text;                   // 0x014
    blSceneObject* m_pButton2Text;                   // 0x018
    blSceneObject* m_pButton3Text;                   // 0x01c
    blSceneObject* m_pUnequipText;                   // 0x020
    blSceneObject* m_pTitleText;                     // 0x024
    blSceneObject* m_pTextField;                     // 0x028: the body text, also the text the keyboard writes to
    blSceneObject* m_pItemTitleText;                 // 0x02c
    blSceneObject* m_pQuantityLabel;                 // 0x030
    blSceneObject* m_pQuantityText;                  // 0x034
    blSceneObject* m_pLevelLabel;                    // 0x038
    blSceneObject* m_pLevelText;                     // 0x03c
    blSceneObject* m_pAttackValueText;               // 0x040
    blSceneObject* m_pBonusTexts[4];                 // 0x044: one per shown bonus row
    blSceneObject* m_pReviveTexts[6];                // 0x054: camp, syringe 1, syringe 2 (two lines each)
    blSceneObject* m_pSmallCurrency;                 // 0x06c: event reward popup
    blSceneObject* m_pLargeCurrency;                 // 0x070
    blSceneObject* m_pRankText;                      // 0x074
    blSceneObject* m_pScoreText;                     // 0x078
    blSceneObject* m_pDescriptionText;               // 0x07c
    blSceneObject* m_pOption1Button;                 // 0x080
    blSceneObject* m_pOption2Button;                 // 0x084
    blSceneObject* m_pAttackText;                    // 0x098
    blSceneObject* m_pHealthText;                    // 0x09c
    blSceneObject* m_pLuckText;                      // 0x0a0
    blSceneObject* m_pEnergyText;                    // 0x0a4
    blSceneObject* m_pCostText;                      // 0x0a8
    blSceneObject* m_pPointsText;                    // 0x0ac
    blSceneObject* m_pTeamNameLabel;                 // 0x0b0
    blSceneObject* m_pTeamNameText;                  // 0x0b4
    blSceneObject* m_pOpenText;                      // 0x0b8
    blSceneObject* m_pInviteText;                    // 0x0bc
    blSceneObject* m_pClosedText;                    // 0x0c0
    blSceneObject* m_pSymbolText;                    // 0x0c4
    blSceneObject* m_pDailyTexts[6];                 // 0x0d8: news title, news text, reward title, days 1 to 3
    blGuardedArray<blSceneObject*, 4> m_teamIndexTexts; // 0x0c8: "n / 10" under each picker
    blGuardedArray<int, 4> m_teamChoice;              // 0x0fc: colour 1, colour 2, symbol, symbol background
    blGuardedArray<blSceneObject*, 10> m_teamSymbols;  // 0x10c
    blGuardedArray<blSceneObject*, 10> m_teamShields;  // 0x134
    // the team creation popup's choices (GetTeamInfoPtr).
    struct STeamInfo {
        u32 permission;   // 0x00: 0 open, 1 invite only, 2 closed
        char name[0x12];  // 0x04
        char fgIcon[0x80]; // 0x18 (popup 0x174)
        char bgIcon[0x80]; // 0x98 (popup 0x1f4)
        u32 bgColour;     // 0x118 (popup 0x274)
        u32 fgColour;     // 0x11c (popup 0x278)
    };
    STeamInfo m_teamInfo;                             // 0x15c
    PopUpInformation* m_pCurrent;                     // 0x27c: the queue head being shown
    blQueue<PopUpInformation, 10> m_queue;            // 0x280: items at +4 on arm
};
