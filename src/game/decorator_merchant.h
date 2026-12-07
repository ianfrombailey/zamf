// the merchant decorator (decorator_merchant.cpp).
#pragma once

#include "bl.h"
#include "bl_mutablearray.h"
#include "character_wrapper.h"

class Inventory;
class blEvent;

namespace zamf {
// a .zfmm merchant manifest's header (the five words before the entries).
struct SMerchantHeader {
    int count;       // 0x00: entries
    u32 name;        // 0x04
    f32 unknown8;    // 0x08
    f32 unknownC;    // 0x0c
    u32 restockHours; // 0x10: 0 takes the default
};
// a manifest entry. ARM size 0x14.
struct SManifestEntry {
    u32 id;       // 0x00: the loot id
    u32 count;    // 0x04
    f32 chance;   // 0x08: 0..1
    u32 currency; // 0x0c: "gold" or another currency hash, 0 keeps the item's own price
    u32 price;    // 0x10
};
} // namespace zamf

// a premium merchant candidate.
struct SPremiumSpawn {
    u32 id;       // 0x0
    u32 currency; // 0x4
    u32 price;    // 0x8
};

int zfDeserializeMerchant(const char* manifest, zamf::SMerchantHeader& header,
    blMutableArray<zamf::SManifestEntry>& entries);

class DMerchant : public CharacterWrapper {
public:
    DMerchant(ICharacter* decorated);
    ~DMerchant() override;
    void SetAdjustments(f32 adjustmentA, f32 adjustmentB);
    Inventory* GetInventory();
    void Init() override;
    void OnTouchMerchant(blEvent* event);
    void OnReadyToShowMenu(blEvent* event);
    void OnMerchantShowing(blEvent* event);
    static void ShowMerchantMenu();
    void ChooseIdleAnimation() override;
    void SetManifest(const char* manifest);
    void SetPremiumManifest(const char* manifest);
    void AddPremiumItemToInventory(u32 item, u32 currency, u32 price);
    void RefreshMerchant(int premium);
    void CleanMerchant();
    void ClearInventory();
    // 0023c464
    u32 GetRestockTime() { return m_restockHours; }
    // 0023c478
    u32 GetName() { return m_name; }

    u32 m_unknown19C;     // +19c
    f32 m_adjustmentA;    // +1a0: the header's 0xc
    f32 m_adjustmentB;    // +1a4: the header's 0x8
    Inventory* m_pInventory; // +1a8
    u32 m_name;           // +1ac
    u32 m_restockHours;   // +1b0
    char m_manifest[0x80]; // +1b4
};
CHECK_OFFSET(DMerchant, m_pInventory, 0x1a8);
CHECK_OFFSET(DMerchant, m_manifest, 0x1b4);
