// the promo manager: promos loaded from the event json, and the one the player sees.
#include "zf_promo_manager.h"

#include "Decomp.h"
#include "bl_func.h"
#include "bl_permdata.h"
#include "bloo/bl_popup.h"
#include "decorator_player.h"
#include "episode_manager.h"

// 003078f0
void PromoManager::Init()
{
    m_numPromos = 0;
    m_pActivePromo = nullptr;
}

// 0030790c
void PromoManager::CleanUp()
{
}

// 00307914
void PromoManager::FindActivePromo()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 now = BlSecondsSince1970(0);
    m_pActivePromo = nullptr;
    for (u32 i = 0; i < m_numPromos; i++) {
        SPromoDesc* promo = &m_promos[i];
        bool eligible = false;
        if (promo->audience == kAudience_All) {
            eligible = true;
        } else if (promo->audience == kAudience_NonSpenders) {
            if (BlPermData_GetUInt(BlHash("boughtCash")) != 0 || BlPermData_GetUInt(BlHash("boughtGold")) != 0)
                continue;
        } else if (promo->audience == kAudience_Spenders) {
            if (BlPermData_GetUInt(BlHash("boughtCash")) == 0 && BlPermData_GetUInt(BlHash("boughtGold")) == 0)
                continue;
        }
        // a spender promo that passes leaves eligible false and ends the search (faithful).
        if (!eligible)
            return;
        bool levelOk = player->GetPlayerLevel() >= promo->minLevel && player->GetPlayerLevel() <= promo->maxLevel;
        if (levelOk && promo->startTime <= now && now <= promo->endTime) {
            m_pActivePromo = promo;
            return;
        }
    }
}

// 00307a84
blErrorCode PromoManager::LoadPromosFromJSON(JSONNODE* json)
{
    m_numPromos = 0;
    JSONNODE* promos = json_get(json, "promos");
    if (promos == nullptr)
        return kBlErrorBadData;

    JSONNODE* node;
    for (u32 i = 0; i < 1000 && (node = json_at(promos, i)) != nullptr; i++) {
        SPromoDesc* promo = &m_promos[m_numPromos];
        BlMemZero(promo, sizeof(SPromoDesc));
        JSONNODE* uid = json_get(node, "uid");
        JSONNODE* spender = json_get(node, "spender_req");
        JSONNODE* minLevel = json_get(node, "min_level");
        JSONNODE* maxLevel = json_get(node, "max_level");
        JSONNODE* title = json_get(node, "title");
        JSONNODE* msg = json_get(node, "msg");
        JSONNODE* startTime = json_get(node, "start_time");
        JSONNODE* endTime = json_get(node, "end_time");
        if (uid == nullptr || spender == nullptr || minLevel == nullptr || maxLevel == nullptr || title == nullptr ||
            msg == nullptr || startTime == nullptr || endTime == nullptr)
            continue;

        L_BlStrCpy(promo->id, json_as_string(uid), 0x80, __FILE__, 138);
        L_BlStrCpy(promo->title, json_as_string(title), 0x80, __FILE__, 139);
        L_BlStrCpy(promo->subtitle, json_as_string(msg), 0x800, __FILE__, 140);
        promo->audience = (u32)json_as_int(spender);
        promo->minLevel = (u32)json_as_int(minLevel);
        promo->maxLevel = (u32)json_as_int(maxLevel);
        promo->startTime = (u32)json_as_int(startTime);
        promo->endTime = (u32)json_as_int(endTime);

        JSONNODE* items = json_get(node, "items");
        if (items == nullptr) {
            m_numPromos++;
            continue;
        }
        promo->numItems = 0;
        u32 n = 0;
        JSONNODE* itemNode;
        for (; n < 32 && (itemNode = json_at(items, promo->numItems)) != nullptr; n++) {
            JSONNODE* type = json_get(itemNode, "type");
            JSONNODE* unique = json_get(itemNode, "unique");
            JSONNODE* id = json_get(itemNode, "id");
            JSONNODE* qty = json_get(itemNode, "qty");
            JSONNODE* discount = json_get(itemNode, "discount");
            JSONNODE* sprite = json_get(itemNode, "sprite");
            JSONNODE* costType = json_get(itemNode, "costtype");
            JSONNODE* cost = json_get(itemNode, "cost");
            JSONNODE* maxPurchases = json_get(itemNode, "max_purchases");
            if (type == nullptr || unique == nullptr || id == nullptr || qty == nullptr || discount == nullptr ||
                sprite == nullptr || costType == nullptr || cost == nullptr) {
                char text[0x80];
                BlStrPrintf(__FILE__, 176, text, 0x80, "D_ Bad Item data: Promo %u item %u\n", i, n);
                blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Bad Promo JSON", text);
                break;
            }
            // the original allows 32 items in a 2 item array (later items overwrite the next promo).
            SPromoItem* item = &promo->items[0] + promo->numItems;
            item->maximum = 1;
            if (maxPurchases != nullptr)
                item->maximum = (u32)json_as_int(maxPurchases);
            item->type = BlHash(json_as_string(type));
            item->variable = BlHash(json_as_string(unique));
            item->item = BlHash(json_as_string(id));
            item->icon = BlHash(json_as_string(sprite));
            item->purchaseType = BlHash(json_as_string(costType));
            item->price = (u32)json_as_int(cost);
            item->amount = (u32)json_as_int(qty);
            item->discount = (u32)json_as_int(discount);
            promo->numItems++;
        }

        if (promo->numItems > 1) {
            JSONNODE* deal = json_get(node, "deal");
            JSONNODE* dealCostType = json_get(node, "deal_costype");
            JSONNODE* dealCost = json_get(node, "deal_cost");
            promo->bundled = 0;
            promo->bundlePurchaseType = 0;
            promo->bundlePrice = 0;
            // faithful: the deal is read only when one of its nodes is missing.
            if (deal == nullptr || dealCostType == nullptr || dealCost == nullptr) {
                promo->bundled = json_as_int(deal);
                promo->bundlePurchaseType = BlHash(json_as_string(dealCostType));
                promo->bundlePrice = (u32)json_as_int(dealCost);
            }
        }
        m_numPromos++;
    }
    return kBlErrorSuccess;
}
