// the dialogs (zamf_dialogs.cpp): the stat point dialog and the "not enough" popups.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "bl_func.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_stringmanager.h"
#include "zamf_utilities.h"

class blEvent;
class blSceneObject;

class ZamfDialogs : public blSingleton<ZamfDialogs> {
public:
    enum EDialog_Type {
        kDialogStats = 1,
    };

    ZamfDialogs();
    ~ZamfDialogs();
    static void Init();

    void LoadResources();
    void UnloadResources();
    void InitializeStats();
    void ShowDialog(u32 type);
    void ShowStatsDialog();
    // type 0 gold, 1 cash, 2 energy
    void ShowNotEnoughDialog(u32 type, u32 amount);
    // instance 0023b838 (IAPStateNew). type 0 gold, 1 cash, 2 energy; the text may hold a %s for the amount, the
    // title defaults to "Spend <currency>". the first three buffers are filled and never used.
    template <class T>
    void ShowSpendDialog(u32 type, u32 amount, const char* text, const char* title, T* object,
        void (T::*accept)(blEvent*), void (T::*cancel)(blEvent*), void* data)
    {
        blPopup::PopUpInformation info;
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* currency = nullptr;
        char unused1[0x80];
        char unused2[0x100];
        char cancelText[0x80];
        char unused3[0x80];
        char amountText[0x80];
        L_BlStrCpy(unused1, "", 0x80, __FILE__, 0xdb);
        L_BlStrCpy(unused2, "", 0x100, __FILE__, 0xdc);
        L_BlStrCpy(cancelText, "", 0x80, __FILE__, 0xdd);
        L_BlStrCpy(unused3, "", 0x80, __FILE__, 0xde);
        L_BlStrCpy(amountText, "", 0x80, __FILE__, 0xdf);
        L_BlStrCpy(cancelText, blSingleton<blStringManager>::Instance()->GetLocalizedString("Cancel", 0x81), 0x20,
            __FILE__, 0xe1);
        BlStrPrintf(__FILE__, 0xe2, amountText, 0x80, "%u", amount);
        if (type == 1) {
            currency = L_GetCashName();
            AddRichTextIcon(amountText, 0x80, kZAMF_FontIcon_Cash, 0);
        } else if (type == 0) {
            currency = L_GetGoldName();
            AddRichTextIcon(amountText, 0x80, kZAMF_FontIcon_Gold, 0);
        } else if (type == 2) {
            currency = L_GetEnergyName();
            AddRichTextIcon(amountText, 0x80, kZAMF_FontIcon_EnergyCurrency, 0);
        }
        BlStrCat(unused3, amountText, 0x80);
        if (title == nullptr)
            BlStrPrintf(__FILE__, 0xfa, info.title, 0x80,
                blSingleton<blStringManager>::Instance()->GetLocalizedString("Spend %s", 0x81), currency);
        else
            BlStrPrintf(__FILE__, 0xfe, info.title, 0x80, "%s", title);
        if (BlStrGetFirstCharOccurrence(const_cast<char*>(text), '%') != nullptr)
            BlStrPrintf(__FILE__, 0x104, info.text, 0x100, text, amountText);
        else
            L_BlStrCpy(info.text, text, 0x100, __FILE__, 0x108);
        blPopup::SetOption1Callback(&info, object, accept, data);
        blPopup::SetOption2Callback(&info, object, cancel, data);
        popup->ShowPopup((blPopup::EPopUpType)1, &info);
    }
    void Hide(blEvent* event);
    void HideStatsDialog(blEvent* event);
    void ModifyStatPoints(blEvent* event);
    void RefreshStatAssignmentUI();
    void ResetPendingPoints(blEvent* event);
    void RespecSkillPoints(blEvent* event);
    void OnResetStats(blEvent* event);
    void CommitStatPoints(blEvent* event);
    void TouchSprite(blEvent* event);
    void StoreSwitchCallback(blEvent* event);
    void StorePushCallback(blEvent* event);
    void OnTouchStatsMoreInfo(blEvent* event);
    void OnTouchStatsBackBtn(blEvent* event);

    // 003fead0: stats_pop_up.bl2d, settings_pop_up.bl2d
    static const char* kResourceNames[2];
    static u32 kStats_AttackColour;
    static u32 kStats_EnergyColour;
    static u32 kStats_HealthColour;
    static u32 kStats_LuckColour;

    blSceneObject* m_pActive;                    // 0x00: the dialog shown
    u32 m_points;                                // 0x04: stat points left to assign
    blGuardedArray<u32, 5> m_pending;            // 0x08: points assigned but not committed, 1 attack .. 4 luck
    int m_dirty;                                 // 0x1c
    int m_allowInvite;                           // 0x20: settings check boxes
    int m_bootPlayer;                            // 0x24
    blGuardedArray<blSceneObject*, 23> m_objects; // 0x28: buttons, texts and stat bars (see InitializeStats)
    blGuardedArray<blSceneObject*, 2> m_dialogs;  // 0x84: kResourceNames
};
