#include "bl_iapmanager.h"

#include "bl_app.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_networkmanager.h"
#include "bl_popup.h"
#include "bl_resourcemgr.h"
#include "bl_sessionm.h"
#include "bl_stringmanager.h"
#include "bl_web.h"

// 000d34a0
blIapManager::blIapManager()
{
    m_ready = false;
    m_querying = false;
    m_pGame = nullptr;
    m_pPending = nullptr;
    m_pSucceeded = nullptr;
    BlMemZero(&m_pIap, sizeof(m_pIap));
    BlMemZero(&m_strings, sizeof(blStringTable));
}

// 000d3518
blIapManager::~blIapManager()
{
    if (m_pGame != nullptr)
        TearDown();
}

// 000d3578
bool blIapManager::Init(IGame* game)
{
    m_pGame = game;
    m_pIap = BlInAppPurchase_Create(1, nullptr, blSingleton<blNetworkManager>::Instance()->GetWebInterface());
    blErrorCode error = BlInAppPurchase_SetObserver(m_pIap, BuySuccessCallback, BuyErrorCallback, nullptr,
        AddAsyncPurchaseCallback, NotifyAsyncAwardedCallback);
    if (error != kBlErrorSuccess) {
        BlDebug_PushError(error, __FILE__, 0x3a, false);
        return false;
    }
    error = DeserialiseIAP();
    if (error != kBlErrorSuccess) {
        BlDebug_PushError(error, __FILE__, 0x42, false);
        return false;
    }
    m_querying = RefreshIAP() == kBlErrorSuccess;
    m_ready = false;
    return m_querying;
}

// 000d367c
void blIapManager::QuerySuccessCallback(void* iap, void* context)
{
    blSingleton<blIapManager>::Instance()->m_ready = true;
    blSingleton<blIapManager>::Instance()->m_querying = false;
}

// 000d369c
void blIapManager::QueryErrorCallback(void* iap, blErrorCode error, void* context)
{
}

// 000d36a8
void blIapManager::VerifyIAPReceiptCB(void* iap, blIAPReceiptVerificationResult result, u32 hash, void* context)
{
    if (result == kBlIAPReceiptInvalid)
        blSingleton<blIapManager>::Instance()->m_pGame->LogLargeEvent("IAP_Invalid_Receipt", "ID_Hash",
            kBlFlurryValInt, &hash);
}

// 000d36ec: the remote bonus applies to the amount given, the logs report the product's own amount.
void blIapManager::BuySuccessCallback(void* iap, void* context, u32 index, u32 hash, u32 rewardType,
    u32 rewardAmount, const u8* receipt, u32 receiptSize)
{
    f32 hardFactor = BlWeb_RemoteConstFloatVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("hard_bonus_factor"), 1.0f);
    f32 softFactor = BlWeb_RemoteConstFloatVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("soft_bonus_factor"), 1.0f);
    u32 hardDifference = static_cast<u32>(BlWeb_RemoteConstFloatVal(
        blSingleton<blNetworkManager>::Instance()->GetWebInterface(), BlHash("hard_bonus_difference"), 0.0f));
    u32 softDifference = static_cast<u32>(BlWeb_RemoteConstFloatVal(
        blSingleton<blNetworkManager>::Instance()->GetWebInterface(), BlHash("soft_bonus_difference"), 0.0f));
    if (BlHash("cash") == rewardType)
        rewardAmount = static_cast<u32>(static_cast<f32>(rewardAmount) * softFactor + static_cast<f32>(softDifference));
    else if (BlHash("gold") == rewardType)
        rewardAmount = static_cast<u32>(static_cast<f32>(rewardAmount) * hardFactor + static_cast<f32>(hardDifference));

    if (blSingleton<blIapManager>::Instance()->m_pPending != nullptr &&
        blSingleton<blIapManager>::Instance()->m_pSucceeded != nullptr) {
        *blSingleton<blIapManager>::Instance()->m_pSucceeded = 1;
        *blSingleton<blIapManager>::Instance()->m_pPending = 0;
    } else {
        char message[0x100];
        const char* purchased =
            blSingleton<blStringManager>::Instance()->GetLocalizedString("You have successfully purchased ", 0x81);
        const char* currency;
        if (BlHash("cash") == rewardType)
            currency = blSingleton<blStringManager>::Instance()->GetLocalizedString(" cash", 0x81);
        else
            currency = blSingleton<blStringManager>::Instance()->GetLocalizedString(" gold", 0x81);
        BlStrPrintf(__FILE__, 0x8d, message, 0x100, "%s %d %s", purchased, rewardAmount, currency);
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Sale Completed", 0x81), message);
    }
    blSingleton<blIapManager>::Instance()->m_pGame->AddCurrency(rewardType, rewardAmount);

    char productId[0x100];
    char country[0x80];
    char price[0x80];
    BlStrPrintf(__FILE__, 0x96, productId, 0x100, "%s", BlInAppPurchase_GetProductId(iap, index));
    BlGetCountryCode(country, 0x80);
    BlStrPrintf(__FILE__, 0x9a, price, 0x80, "%s", BlInAppPurchase_GetProductPrice(iap, index));
    u32 amount = BlInAppPurchase_GetProductRewardAmount(iap, index);
    u32 type = BlInAppPurchase_GetProductRewardType(iap, index);
    blSingleton<blIapManager>::Instance()->m_pGame->LogLargeEvent("IAP_Full", "ID", kBlFlurryValString, productId);
    IGame* game = blSingleton<blIapManager>::Instance()->m_pGame;
    game->LogReducedEvent("IAP_Completed", "Country", kBlFlurryValString, country, "eventValue", kBlFlurryValInt,
        &amount, "externalRef", kBlFlurryValString, productId, "info", kBlFlurryValString, price, "info1",
        kBlFlurryValString, BlHash("cash") == type ? "soft" : "hard");
    BlSessionM_LogAction("ZAMF_IAP");
}

// 000d3b5c
void blIapManager::BuyErrorCallback(void* iap, blErrorCode error, void* context, u32 index)
{
    if (blSingleton<blIapManager>::Instance()->m_pPending != nullptr &&
        blSingleton<blIapManager>::Instance()->m_pSucceeded != nullptr) {
        *blSingleton<blIapManager>::Instance()->m_pSucceeded = 0;
        *blSingleton<blIapManager>::Instance()->m_pPending = 0;
    } else {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Sale incomplete", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Your in app purchase did not succeed.",
                0x81));
    }
}

// 000d3bf4
void blIapManager::AddAsyncPurchaseCallback(void* iap, void* context, u32 index, u32 hash, u32 rewardType,
    u32 rewardAmount, const u8* receipt, u32 receiptSize)
{
}

// 000d3c04
void blIapManager::NotifyAsyncAwardedCallback(void* iap, void* context, bool awarded)
{
}

// 000d3c14
bool blIapManager::CanMakePurchases()
{
    return BlInAppPurchase_CanMakePurchases(m_pIap) != 0;
}

// 000d3c34
int blIapManager::TearDown()
{
    if (m_strings.owned != 0)
        BlStringTable_Free(&m_strings);
    BlMemZero(&m_strings, sizeof(blStringTable));
    BlInAppPurchase_Destroy(m_pIap);
    m_pGame = nullptr;
    m_list.RemoveAllItems();
    return 1;
}

// 000d3c7c
blErrorCode blIapManager::RefreshIAP()
{
    m_ready = false;
    m_querying = false;
    return BlInAppPurchase_QueryProducts(m_pIap, QuerySuccessCallback, QueryErrorCallback, nullptr);
}

// 000d3cc4: a count, then six string offsets per product, then the string table. the buffer leaks when the
// load fails.
blErrorCode blIapManager::DeserialiseIAP()
{
    void* buffer = BlMutableBuffer_CreateInt(0x4b4, __FILE__, 0xf2, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("zfproducts.blip", 0x70696c62, 1, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    u32* entry = data + 1;
    if (m_strings.owned != 0) {
        BlStringTable_Free(&m_strings);
        BlMemZero(&m_strings, sizeof(blStringTable));
    }
    BlStringTable_SerializeIntoNewData(&m_strings, reinterpret_cast<const u8*>(entry + data[0] * 6), nullptr);
    for (u32 i = 0; i < data[0]; i++) {
        bloo::blIAPProduct product;
        product.id = BlStringTable_RemapString(&m_strings, reinterpret_cast<const char*>(uintptr_t(entry[0])));
        product.rewardType = entry[1];
        product.rewardAmount = entry[2];
        product.name = BlStringTable_RemapString(&m_strings, reinterpret_cast<const char*>(uintptr_t(entry[3])));
        product.desc = BlStringTable_RemapString(&m_strings, reinterpret_cast<const char*>(uintptr_t(entry[4])));
        product.price = BlStringTable_RemapString(&m_strings, reinterpret_cast<const char*>(uintptr_t(entry[5])));
        if (product.rewardType == BlHash("energy"))
            m_energy.PushBack(product);
        else
            error = BlInAppPurchase_AddProduct(m_pIap, product.id, product.rewardType, product.rewardAmount,
                product.name, product.desc);
        if (error != kBlErrorSuccess)
            break;
        entry += 6;
    }
    BlMutableBuffer_Destroy(buffer);
    return error;
}

// 000d3e80
blMutableArray<bloo::blIAPProduct>* blIapManager::GetList(u32 rewardType)
{
    m_list.RemoveAllItems();
    u32 count = BlInAppPurchase_GetNumProducts(m_pIap);
    for (u32 i = 0; i < count; i++) {
        u32 type = BlInAppPurchase_GetProductRewardType(m_pIap, i);
        if (type == rewardType) {
            bloo::blIAPProduct product;
            product.rewardType = type;
            product.rewardAmount = BlInAppPurchase_GetProductRewardAmount(m_pIap, i);
            product.id = BlInAppPurchase_GetProductId(m_pIap, i);
            product.price = BlInAppPurchase_GetProductPrice(m_pIap, i);
            product.desc = BlInAppPurchase_GetProductDesc(m_pIap, i);
            product.name = BlInAppPurchase_GetProductName(m_pIap, i);
            m_list.PushBack(product);
        }
    }
    return &m_list;
}

// 000d3f68: the name goes as the context. the original leaves the index unset when no product matches; here it
// is the count, so the store rejects it.
blErrorCode blIapManager::TryPurchase(bloo::blIAPProduct& product, int* pending, int* succeeded)
{
    m_pPending = pending;
    m_pSucceeded = succeeded;
    *m_pSucceeded = 0;
    *m_pPending = 1;
    u32 count = BlInAppPurchase_GetNumProducts(m_pIap);
    u32 index = count;
    for (u32 i = 0; i < count; i++) {
        if (BlStrCmp(BlInAppPurchase_GetProductId(m_pIap, i), product.id) == 0) {
            index = i;
            break;
        }
    }
    blErrorCode error = BlInAppPurchase_MakePurchase(m_pIap, index, BuySuccessCallback, BuyErrorCallback,
        const_cast<char*>(product.name), nullptr);
    if (error != kBlErrorSuccess)
        BlDebug_PushError(error, __FILE__, 0x166, false);
    return error;
}
