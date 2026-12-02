package com.glu.blammo;

import android.app.Activity;
import android.util.Log;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import com.glu.plugins.ainapppurchase.IAPEnvironment;
import com.glu.plugins.ainapppurchase.IAPType;
import com.glu.plugins.astats.MobileAppTrackerGlu;
import java.util.HashMap;
import java.util.List;

// the game's side of the in-app purchase plugin. store skus are lower case; the game's product names end in an upper
// case part (productToUpperCase).
public class BlammoIAPEnvironment implements IAPEnvironment {
    // the dollar price of each product, for mobileapptracker revenue events
    private static HashMap<String, Float> iapMapping;
    private Activity currentActivity;
    public String currentSku;
    private boolean iapSupported = false;
    private boolean subscriptionSupported = false;
    private boolean serviceConnected = false;

    public BlammoIAPEnvironment(Activity a) {
        this.currentActivity = a;
        iapMapping = new HashMap<String, Float>();
        iapMapping.put("com.glu.zamf1.small_gold_stack_1", 4.99f);
        iapMapping.put("com.glu.zamf1.medium_gold_stack_1", 9.99f);
        iapMapping.put("com.glu.zamf1.large_gold_stack_1", 19.99f);
        iapMapping.put("com.glu.zamf1.xl_gold_stack_1", 39.99f);
        iapMapping.put("com.glu.zamf1.xxl_gold_stack_1", 99.99f);
        iapMapping.put("com.glu.zamf1.small_cash_stack_1", 4.99f);
        iapMapping.put("com.glu.zamf1.medium_cash_stack_1", 9.99f);
        iapMapping.put("com.glu.zamf1.large_cash_stack_1", 19.99f);
        iapMapping.put("com.glu.zamf1.xl_cash_stack_1", 39.99f);
        iapMapping.put("com.glu.zamf1.xxl_cash_stack_1", 99.99f);
    }

    public Float getCurrencyMapping(String sku) {
        return iapMapping.get(sku);
    }

    @Override
    public void onBillingSupported(boolean supported) {
        this.iapSupported = supported;
    }

    @Override
    public Activity currentActivity() {
        return this.currentActivity;
    }

    @Override
    public void onSubscriptionSupported(boolean supported) {
        this.subscriptionSupported = supported;
    }

    // nothing is done with the user id, even on amazon (market type 1).
    @Override
    public void onGetUserIdResponse(String response) {
        if (Blammo.m_marketType == 1) {
        }
    }

    @Override
    public void onConnectionStatusChanged(String code, boolean connecting, String message) {
        if (code != null && code.equals(AInAppPurchase.IAP.IAP_RESPONSE_SUCCESS) && connecting) {
            this.serviceConnected = true;
            Blammo.refreshIAP();
        } else {
            this.serviceConnected = false;
        }
    }

    // the game awards the product; then the revenue is tracked and the receipt confirmed.
    @Override
    public void onReceiptPending(String token, String sku, String developerPayload, String data, String signature,
        IAPType type, int flags) {
        log("onReceiptPending( " + token + " " + sku + " " + developerPayload + " " + data);
        boolean awarded = Blammo.onPurchaseResponse(true,
            productToUpperCase((sku == null || sku.isEmpty()) ? this.currentSku : sku));
        if (awarded) {
            Float iapMappedPrice = iapMapping.get(sku);
            if (iapMappedPrice != null) {
                MobileAppTrackerGlu.trackAction("iap_purchased", iapMappedPrice.floatValue(), "");
            } else {
                Log.d("MAT", "MAT revenue tracking failed: " + sku);
            }
            AInAppPurchase.confirm(token, sku, type);
        }
    }

    @Override
    public void onReceiptRejected(String token, String sku, String developerPayload, String data, String signature,
        IAPType type, int flags) {
    }

    @Override
    public void onPurchaseCancelled(String message, String sku, IAPType type, int flags) {
        log("onPurchaseCancelled - Message: " + message + " - Sku: " + sku + " - CurrentSku: " + this.currentSku);
        if (sku == null || sku.isEmpty()) {
            sku = this.currentSku;
        }
        Blammo.onPurchaseResponse(false, productToUpperCase(sku));
        this.currentSku = null;
    }

    @Override
    public void onPurchaseFailed(String message, String sku, IAPType type, int flags) {
        log("onPurchaseFailed - Message: " + message + " Sku: " + sku + " CurrentSku: " + this.currentSku);
        if (sku == null || sku.isEmpty()) {
            sku = this.currentSku;
        }
        Blammo.onPurchaseResponse(false, productToUpperCase(sku));
        this.currentSku = null;
    }

    @Override
    public void onQueryStoreItemsResponseSuccessful(List<String> skus) {
        log("onQueryStoreItemsResponseSuccessful! skus.length: " + skus.size());
        String[] array = skus.toArray(new String[skus.size()]);
        for (int i = 0; i < array.length; i++) {
            array[i] = productToUpperCase(array[i]);
        }
        Blammo.onQueryStoreItemsResponse(array);
    }

    @Override
    public void onQueryStoreItemsResponseFailed(String message) {
    }

    public void queryStoreItems(String[] skus) {
        for (int i = 0; i < skus.length; i++) {
            skus[i] = skus[i].toLowerCase();
        }
        AInAppPurchase.queryStoreItems(true, skus);
    }

    public String getPrice(String sku) {
        log("getPrice: " + sku.toLowerCase());
        return AInAppPurchase.getPrice(sku.toLowerCase());
    }

    public void log(String s) {
        Log.d("AInAppPurchase - Blammo", s);
    }

    public boolean isBillingSupported() {
        return this.iapSupported && this.serviceConnected;
    }

    public boolean isSubscriptionSupported() {
        return this.subscriptionSupported;
    }

    // the last dot separated part in upper case: com.glu.zamf1.small_gold_stack_1 -> com.glu.zamf1.SMALL_GOLD_STACK_1.
    public String productToUpperCase(String sku) {
        if (sku == null) {
            return "";
        }
        String[] temp = sku.split("\\.");
        temp[temp.length - 1] = temp[temp.length - 1].toUpperCase();
        String returnString = temp[0];
        for (int j = 1; j < temp.length; j++) {
            returnString = returnString + "." + temp[j];
        }
        return returnString;
    }
}
