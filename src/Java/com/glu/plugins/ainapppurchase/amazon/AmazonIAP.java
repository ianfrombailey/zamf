package com.glu.plugins.ainapppurchase.amazon;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.util.Log;
import com.amazon.inapp.purchasing.BasePurchasingObserver;
import com.amazon.inapp.purchasing.GetUserIdResponse;
import com.amazon.inapp.purchasing.Item;
import com.amazon.inapp.purchasing.ItemDataResponse;
import com.amazon.inapp.purchasing.Offset;
import com.amazon.inapp.purchasing.PurchaseResponse;
import com.amazon.inapp.purchasing.PurchaseUpdatesResponse;
import com.amazon.inapp.purchasing.PurchasingManager;
import com.amazon.inapp.purchasing.Receipt;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import com.glu.plugins.ainapppurchase.IAPType;
import com.google.gson.Gson;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Hashtable;
import java.util.Map;

public class AmazonIAP implements AInAppPurchase.IAP {
    private static boolean sandbox = false;
    private AmazonPurchaseObserver mAmazonPurchaseObserver;
    private Hashtable<String, Item> store_items = new Hashtable<>();

    private class AmazonPurchaseObserver extends BasePurchasingObserver {
        public AmazonPurchaseObserver(Context context) {
            super(context);
        }

        @Override
        public void onSdkAvailable(boolean isSandboxMode) {
            AmazonIAP.log("onSdkAvailable recieved: Response -" + isSandboxMode);
            AmazonIAP.sandbox = isSandboxMode;
            AInAppPurchase.onBillingSupported(true);
            PurchasingManager.initiateGetUserIdRequest();
        }

        @Override
        public void onGetUserIdResponse(GetUserIdResponse getUserIdResponse) {
            String code;
            AmazonIAP.log("onGetUserIdResponse recieved: Response -" + getUserIdResponse);
            AmazonIAP.log("RequestId:" + getUserIdResponse.getRequestId());
            AmazonIAP.log("IdRequestStatus:" + getUserIdResponse.getUserIdRequestStatus());
            String message = null;
            if (getUserIdResponse.getUserIdRequestStatus() == GetUserIdResponse.GetUserIdRequestStatus.SUCCESSFUL) {
                String userId = getUserIdResponse.getUserId();
                if (userId != null) {
                    AInAppPurchase.onSubscriptionSupported(true);
                }
                AInAppPurchase.onGetUserIdResponse(userId);
                code = AInAppPurchase.IAP.IAP_RESPONSE_SUCCESS;
            } else {
                code = AInAppPurchase.IAP.IAP_RESPONSE_ERROR;
                message = String.format("Status %s", getUserIdResponse.getUserIdRequestStatus());
            }
            AInAppPurchase.onConnectionStatusChanged(code, true, message);
        }

        @Override
        public void onItemDataResponse(ItemDataResponse itemDataResponse) {
            AmazonIAP.log("onItemDataResponse recieved");
            AmazonIAP.log("ItemDataRequestStatus" + itemDataResponse.getItemDataRequestStatus());
            AmazonIAP.log("ItemDataRequestId" + itemDataResponse.getRequestId());
            ArrayList<String> allSkus = new ArrayList<>();
            switch (itemDataResponse.getItemDataRequestStatus()) {
                case SUCCESSFUL_WITH_UNAVAILABLE_SKUS:
                    for (String s : itemDataResponse.getUnavailableSkus()) {
                        AmazonIAP.log("Unavailable SKU:" + s);
                    }
                    break;
                case SUCCESSFUL:
                    break;
                case FAILED:
                    AInAppPurchase.onQueryStoreItemsResponseFailed("Failed");
                    return;
                default:
                    return;
            }
            Map<String, Item> items = itemDataResponse.getItemData();
            for (String key : items.keySet()) {
                Item i = items.get(key);
                AmazonIAP.this.store_items.put(i.getSku(), i);
            }
            allSkus.addAll(items.keySet());
            if (itemDataResponse.getUnavailableSkus() != null) {
                allSkus.addAll(itemDataResponse.getUnavailableSkus());
            }
            AInAppPurchase.onQueryStoreItemsResponseSuccessful(allSkus);
        }

        private String genJSON(Receipt r) {
            if (r == null) {
                return "{}";
            }
            Gson gs = new Gson();
            return gs.toJson(r);
        }

        @Override
        public void onPurchaseResponse(PurchaseResponse purchaseResponse) {
            AmazonIAP.log("onPurchaseResponse recieved");
            AmazonIAP.log("PurchaseRequestStatus:" + purchaseResponse.getPurchaseRequestStatus());
            if (purchaseResponse.getPurchaseRequestStatus() != PurchaseResponse.PurchaseRequestStatus.SUCCESSFUL) {
                int flags = AmazonIAP.sandbox ? 2 : 0;
                AInAppPurchase.onPurchaseFailed("Request failed", "", IAPType.UNKNOWN, flags);
            } else {
                handleReceipt(purchaseResponse.getReceipt(), false);
            }
        }

        @Override
        public void onPurchaseUpdatesResponse(PurchaseUpdatesResponse purchaseUpdatesResponse) {
            AmazonIAP.log("onPurchaseUpdatesRecived recieved: Response -" + purchaseUpdatesResponse);
            AmazonIAP.log("PurchaseUpdatesRequestStatus:" + purchaseUpdatesResponse.getPurchaseUpdatesRequestStatus());
            AmazonIAP.log("RequestID:" + purchaseUpdatesResponse.getRequestId());
            if (purchaseUpdatesResponse.getPurchaseUpdatesRequestStatus() != PurchaseUpdatesResponse.PurchaseUpdatesRequestStatus.SUCCESSFUL) {
                AmazonIAP.logE("Request failed");
                return;
            }
            for (Receipt r : purchaseUpdatesResponse.getReceipts()) {
                handleReceipt(r, true);
            }
            Offset off = purchaseUpdatesResponse.getOffset();
            if (purchaseUpdatesResponse.isMore()) {
                AmazonIAP.log("Initiating Another Purchase Updates with offset: " + off.toString());
                PurchasingManager.initiatePurchaseUpdatesRequest(off);
            }
        }

        private void handleReceipt(Receipt receipt, boolean queried) {
            int flags = 0;
            if (queried) {
                flags = 0 | 1;
            }
            if (AmazonIAP.sandbox) {
                flags |= 2;
            }
            if (receipt != null) {
                IAPType type = AmazonIAP.getIapType(receipt.getItemType());
                String token = receipt.getPurchaseToken();
                String sku = receipt.getSku();
                String data = genJSON(receipt);
                AInAppPurchase.onReceiptPending(token, sku, "", data, "", type, flags);
                return;
            }
            AInAppPurchase.onPurchaseFailed("No receipt", null, IAPType.UNKNOWN, flags);
        }
    }

    @Override
    public void init(Activity activity, String junk, String moreJunk) {
        AInAppPurchase.onBillingSupported(false);
        AInAppPurchase.onSubscriptionSupported(false);
        this.mAmazonPurchaseObserver = new AmazonPurchaseObserver(activity);
        PurchasingManager.registerObserver(this.mAmazonPurchaseObserver);
    }

    @Override
    public void destroy() {
        this.mAmazonPurchaseObserver = null;
    }

    @Override
    public void queryStoreItems(String[] skus) {
        if (this.store_items == null) {
            this.store_items = new Hashtable<>();
        }
        PurchasingManager.initiateItemDataRequest(new HashSet(Arrays.asList(skus)));
    }

    @Override
    public String getPrice(String sku) {
        String price;
        try {
            if (this.store_items == null || !this.store_items.containsKey(sku)) {
                logE("Item details not available for " + sku);
                price = "";
            } else {
                price = this.store_items.get(sku).getPrice();
            }
            return price;
        } catch (Exception e) {
            if (AInAppPurchase.DEBUG) {
                e.printStackTrace();
            }
            return "";
        }
    }

    @Override
    public String getTitle(String sku) {
        String title;
        try {
            if (this.store_items == null || !this.store_items.containsKey(sku)) {
                logE("Item details not available for " + sku);
                title = "";
            } else {
                title = this.store_items.get(sku).getTitle();
            }
            return title;
        } catch (Exception e) {
            if (AInAppPurchase.DEBUG) {
                e.printStackTrace();
            }
            return "";
        }
    }

    @Override
    public String getDescription(String sku) {
        String description;
        try {
            if (this.store_items == null || !this.store_items.containsKey(sku)) {
                logE("Item details not available for " + sku);
                description = "";
            } else {
                description = this.store_items.get(sku).getDescription();
            }
            return description;
        } catch (Exception e) {
            if (AInAppPurchase.DEBUG) {
                e.printStackTrace();
            }
            return "";
        }
    }

    @Override
    public IAPType getType(String sku) {
        if (this.store_items == null || !this.store_items.containsKey(sku)) {
            logE("Item details not available for " + sku);
            return IAPType.UNKNOWN;
        }
        Item.ItemType type = this.store_items.get(sku).getItemType();
        IAPType ret = getIapType(type);
        if (ret == IAPType.UNKNOWN) {
            logE(String.format("Unknown type %s", type));
            return ret;
        }
        return ret;
    }

    @Override
    public void requestPurchase(String sku, IAPType type, String developerPayload) {
        PurchasingManager.initiatePurchaseRequest(sku);
    }

    @Override
    public void confirm(String token, String sku, IAPType type) {
        log(String.format("Confirm(sku=%s, token=%s, type=%s)", token, sku, type));
    }

    @Override
    public void queryOwnedItems() {
        PurchasingManager.initiatePurchaseUpdatesRequest(Offset.BEGINNING);
    }

    @Override
    public void onActivityResult(int requestCode, int resultCode, Intent data) {
    }

    private static IAPType getIapType(Item.ItemType type) {
        switch (type) {
            case CONSUMABLE:
                return IAPType.INAPPPURCHASE_UNMANAGED;
            case ENTITLED:
                return IAPType.INAPPPURCHASE_MANAGED;
            case SUBSCRIPTION:
                return IAPType.SUBSCRIPTION;
            default:
                logE(String.format("Unknown item type %s", type));
                return IAPType.UNKNOWN;
        }
    }

    private static void log(String msg) {
        if (AInAppPurchase.DEBUG) {
            Log.d("AInAppPurchase.AmazonIAP", msg);
        }
    }

    private static void logE(String msg) {
        if (AInAppPurchase.DEBUG) {
            Log.e("AInAppPurchase.AmazonIAP", msg);
        }
    }
}
