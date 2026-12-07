// the game's store: products from zfproducts.blip, purchases through BlInAppPurchase (bl_iapmanager.cpp).
// ARM size 0x40.
#pragma once

#include "bl_inapppurchase.h"
#include "bl_mutablearray.h"
#include "bl_singleton.h"
#include "bl_stringtable.h"

class IGame;

namespace bloo {
// ARM size 0x18.
struct blIAPProduct {
    const char* id;    // 0x00
    u32 rewardType;    // 0x04: hash of "cash", "gold", "energy", ...
    u32 rewardAmount;  // 0x08
    const char* name;  // 0x0c
    const char* desc;  // 0x10
    const char* price; // 0x14
};
} // namespace bloo

enum blIAPReceiptVerificationResult {
    kBlIAPReceiptInvalid = 2,
};

class blIapManager : public blSingleton<blIapManager> {
public:
    blIapManager();
    ~blIapManager();
    bool Init(IGame* game);
    static void QuerySuccessCallback(void* iap, void* context);
    static void QueryErrorCallback(void* iap, blErrorCode error, void* context);
    static void VerifyIAPReceiptCB(void* iap, blIAPReceiptVerificationResult result, u32 hash, void* context);
    static void BuySuccessCallback(void* iap, void* context, u32 index, u32 hash, u32 rewardType, u32 rewardAmount,
        const u8* receipt, u32 receiptSize);
    static void BuyErrorCallback(void* iap, blErrorCode error, void* context, u32 index);
    static void AddAsyncPurchaseCallback(void* iap, void* context, u32 index, u32 hash, u32 rewardType,
        u32 rewardAmount, const u8* receipt, u32 receiptSize);
    static void NotifyAsyncAwardedCallback(void* iap, void* context, bool awarded);
    bool CanMakePurchases();
    int TearDown();
    blErrorCode RefreshIAP();
    blErrorCode DeserialiseIAP();
    blMutableArray<bloo::blIAPProduct>* GetList(u32 rewardType);
    blErrorCode TryPurchase(bloo::blIAPProduct& product, int* pending, int* succeeded);
    // 00235084
    blMutableArray<bloo::blIAPProduct>* GetEnergy() { return &m_energy; }
    // 00235094
    bool IsReadyForIAP() { return m_ready; }
    // 002350a4: the store treats a running query as an error.
    bool IsIAPError() { return m_querying; }
    // 002350b4
    void StopWaitingOnPurchase()
    {
        m_pPending = nullptr;
        m_pSucceeded = nullptr;
    }

    bool m_ready;                                    // 0x00: the products were queried
    bool m_querying;                                 // 0x01
    IGame* m_pGame;                                  // 0x04
    int* m_pPending;                                 // 0x08: the caller's flags for the running purchase
    int* m_pSucceeded;                               // 0x0c
    void* m_pIap;                                    // 0x10
    blStringTable m_strings;                         // 0x14
    blMutableArray<bloo::blIAPProduct> m_energy;     // 0x28: energy products, not sold through the store
    blMutableArray<bloo::blIAPProduct> m_list;       // 0x34: GetList's result
};
