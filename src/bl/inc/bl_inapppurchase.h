// in-app purchases through the java store, from bl_inapppurchase.cpp.
#pragma once

#include "bl.h"

typedef void (*BlIapQueryFunc)(void* iap, void* context);
typedef void (*BlIapQueryErrorFunc)(void* iap, blErrorCode error, void* context);
// (iap, context, product index, product hash, reward type, reward amount, receipt, receipt size)
typedef void (*BlIapPurchaseFunc)(void* iap, void* context, u32 index, u32 hash, u32 rewardType, u32 rewardAmount,
                                  const u8* receipt, u32 receiptSize);
typedef void (*BlIapPurchaseErrorFunc)(void* iap, blErrorCode error, void* context, u32 index);
typedef void (*BlIapAwardedFunc)(void* iap, void* context, bool awarded);

void* BlInAppPurchase_Create(u32 value, const char* name, void* context);
blErrorCode BlInAppPurchase_SetObserver(void* iap, BlIapPurchaseFunc purchase, BlIapPurchaseErrorFunc error,
                                        void* context, BlIapPurchaseFunc restore, BlIapAwardedFunc awarded);
void BlInAppPurchase_Destroy(void* iap);
bool BlInAppPurchase_CanMakePurchases(void* iap);
blErrorCode BlInAppPurchase_QueryProducts(void* iap, BlIapQueryFunc done, BlIapQueryErrorFunc error, void* context);
u32 BlInAppPurchase_GetNumProducts(void* iap);
u32 BlInAppPurchase_GetNumAvailableProducts(void* iap);
u32 BlInAppPurchase_LookupProductIndexById(void* iap, u32 hash);
const char* BlInAppPurchase_GetProductId(void* iap, u32 index);
const char* BlInAppPurchase_GetProductPrice(void* iap, u32 index);
const char* BlInAppPurchase_GetProductName(void* iap, u32 index);
const char* BlInAppPurchase_GetProductDesc(void* iap, u32 index);
u32 BlInAppPurchase_GetProductRewardType(void* iap, u32 index);
u32 BlInAppPurchase_GetProductRewardAmount(void* iap, u32 index);
blErrorCode BlInAppPurchase_AddProduct(void* iap, const char* id, u32 rewardType, u32 rewardAmount, const char* name,
                                       const char* description);
blErrorCode BlInAppPurchase_SetRewardType(void* iap, u32 index, u32 rewardType, u32 rewardAmount);
blErrorCode BlInAppPurchase_MakePurchase(void* iap, u32 index, BlIapPurchaseFunc purchase,
                                         BlIapPurchaseErrorFunc error, void* context, BlIapPurchaseFunc restore);
blErrorCode BlInAppPurchase_RestorePurchases(void* iap, BlIapPurchaseFunc purchase, BlIapPurchaseErrorFunc error,
                                             void* context, BlIapPurchaseFunc restore);
