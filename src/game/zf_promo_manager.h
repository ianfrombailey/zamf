// the promo manager (zf_promo_manager.cpp).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "libjson.h"
#include "bloo/bl_singleton.h"
#include "Decomp.h"

class PromoManager : public blSingleton<PromoManager> {
public:
    // 001aaee4
    PromoManager() {}
    // 0030bff4
    ~PromoManager() { CleanUp(); }
    void Init();
    void CleanUp();
    void FindActivePromo();
    blErrorCode LoadPromosFromJSON(JSONNODE* json);

    // a promo item.
    struct SPromoItem {
        u32 type;         // 0x00: a PromoHud::kPromoItemType_ hash
        u32 variable;     // 0x04: the episode variable counting purchases ("unique")
        u32 item;         // 0x08: the item id for an item
        u32 amount;       // 0x0c
        u32 discount;     // 0x10: percent off, 0 shows "Sale"
        u32 icon;         // 0x14: the marker sprite
        u32 purchaseType; // 0x18: a PromoHud::kPromoPurchaseType_ hash
        u32 price;        // 0x1c
        u32 maximum;      // 0x20: purchases allowed
    };
    // who sees a promo ("spender_req").
    enum {
        kAudience_All = 0,
        kAudience_NonSpenders = 1,
        kAudience_Spenders = 2,
    };
    struct SPromoDesc {
        char id[0x80];          // 0x00
        u32 audience;           // 0x80: kAudience_
        u32 minLevel;           // 0x84
        u32 maxLevel;           // 0x88
        char title[0x80];       // 0x8c
        char subtitle[0x800];   // 0x10c
        u32 startTime;          // 0x90c: seconds since 1970
        u32 endTime;            // 0x910
        int bundled;            // 0x914
        u32 bundlePurchaseType; // 0x918: both items together
        u32 bundlePrice;        // 0x91c
        u32 numItems;           // 0x920
        SPromoItem items[2];    // 0x924
    };

    // 001aaefc
    SPromoDesc* GetActivePromo() { return m_pActivePromo; }

    SPromoDesc* m_pActivePromo;                // 0x00
    blGuardedArray<SPromoDesc, 256> m_promos;  // 0x04
    u32 m_numPromos;                           // 0x96c04
};
CHECK_SIZE(PromoManager::SPromoDesc, 0x96c);
CHECK_OFFSET(PromoManager::SPromoDesc, items, 0x924);
CHECK_OFFSET(PromoManager, m_numPromos, 0x96c04);
