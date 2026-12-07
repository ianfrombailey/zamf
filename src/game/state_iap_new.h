// the store state (state_iap_new.cpp): gold, cash and energy products in three tabs.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_callbackwrapper.h"
#include "bloo/bl_iapmanager.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blEvent;
class blSceneObject;

// the tapjoy currency ids (003fe9b0, 003fe9b4).
extern const char* kTapjoyCurrencyId_Gold;
extern const char* kTapjoyCurrencyId_Cash;

class IAPStateNew : public virtual blGameState, public blSingleton<IAPStateNew> {
public:
    // a product card. ARM size 0x24.
    struct SIAPProduct {
        blSceneObject* pTitle;        // 0x00: the amount text
        blSceneObject* pPrice;        // 0x04
        bloo::blIAPProduct product;   // 0x08
        int shown;                    // 0x20
    };

    static const char* pCashFmt;        // 003fe998
    static const char* pGoldFmt;        // 003fe99c
    static const char* pEnergyFmt;      // 003fe9a0
    static const char* pTitleMarkerFmt; // 003fe9a4
    static const char* pPriceMarkerFmt; // 003fe9a8
    static const char* pBgMarkerFmt;    // 003fe9ac
    static const char* kResourceNames[1]; // 003fe9b8
    static u32 kIAPTab_Gold;      // 0040fab8
    static u32 kIAPTab_Cash;      // 0040fabc
    static u32 kIAPTab_Energy;    // 0040fac0
    static u32 kIAPTab_Gold_Up;   // 0040fac4
    static u32 kIAPTab_Cash_Up;   // 0040fac8
    static u32 kIAPTab_Energy_Up; // 0040facc

    IAPStateNew();
    ~IAPStateNew();
    void Init() override;
    void OnShowMOTD(blEvent* event);
    void OnOpenIAPCash(blEvent* event);
    void OnOpenIAPGold(blEvent* event);
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void ShowPurchaseAnim(blEvent* event);
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    void LoadResources();
    void RegisterTouchEvents();
    void UnregisterTouchEvents();
    void InitializeIAPProducts();
    void InitializeScenes();
    void ShowBusyWait();
    void HideBusyWait();
    int RefreshProducts();
    void ShowProducts(u32 rewardType);
    void ShowGoldItems();
    void ShowCashItems();
    void ShowEnergyItems();
    void HideIAPProduct(u32 index);
    void ShowIAPProduct(u32 index, int iconOnly);
    void SwitchToTab(u32 tab, int force);
    void SetTargetItems(u32 tab);
    void SelectedIAPProduct(blEvent* event);
    void ShowTapJoyGold(blEvent* event);
    void ShowTapJoyCash(blEvent* event);
    void SpriteTouchDown(blEvent* event);
    void SpriteTouchUp(blEvent* event);
    void Close(blEvent* event);
    void PurchaseEnergyCallback(blEvent* event);
    void DummyCallback(blEvent* event);
    int HandleBackKey() override;
    // instances: 0018f7c8 (DPlayer), 001aa148 (EnemyHud), 001c6ae4 (EpisodeManager). the two u32s and the data
    // are unused.
    template <class T> void SetPurchaseCallback(u32, u32, T* object, void (T::*method)(blEvent*), void*)
    {
        m_purchaseCallback.Bind(object, method);
        m_purchasePending = 1;
    }

    int m_refreshing;                    // 0x004: a product refresh is running
    int m_busy;                          // 0x008: the busy wait is up
    int m_purchasing;                    // 0x00c
    int m_tryPending;                    // 0x010: TryPurchase's outs
    int m_trySucceeded;                  // 0x014
    int m_purchasePending;               // 0x018: the purchase callback is set
    int m_unavailable;                   // 0x01c
    int m_tapjoyShown;                   // 0x020
    u32 m_targetItems;                   // 0x024: the tab to open on (3 none)
    u32 m_tab;                           // 0x028: 0 gold, 1 cash, 2 energy, 3 none
    u32 m_productCount;                  // 0x02c
    f32 m_waitTime;                      // 0x030
    f32 m_hardBonusFactor;               // 0x034
    f32 m_softBonusFactor;               // 0x038
    u32 m_hardBonusDifference;           // 0x03c
    u32 m_softBonusDifference;           // 0x040
    blSceneObject* m_pUnavailableText;   // 0x044
    blSceneObject* m_pBusyText;          // 0x048
    blSceneObject* m_pTitle;             // 0x04c
    bloo::blIAPProduct* m_pSelected;     // 0x050
    u32 m_selectedIndex;                 // 0x054
    blCallbackWrapper m_purchaseCallback; // 0x058: called after a purchase
    blGuardedArray<SIAPProduct, 8> m_products; // 0x064
    blGuardedArray<blSceneObject*, 1> m_scenes; // 0x184: kResourceNames
};
CHECK_SIZE(IAPStateNew::SIAPProduct, 0x24);
CHECK_OFFSET(IAPStateNew, m_purchaseCallback, 0x58);
CHECK_OFFSET(IAPStateNew, m_products, 0x64);
CHECK_OFFSET(IAPStateNew, m_scenes, 0x184);
