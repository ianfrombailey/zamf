package com.glu.plugins.ainapppurchase.googlev3;

import android.os.Bundle;
import android.os.RemoteException;
import com.android.vending.billing.IInAppBillingService;
import java.util.ArrayList;
import java.util.Hashtable;
import java.util.List;
import org.json.JSONException;
import org.json.JSONObject;

public class QueryStoreItemsTask implements Runnable {
    private static final int MAX_SKUS_PER_REQUEST = 20;
    private final StoreItemsResultHandler handler;
    private final Hashtable<String, JSONObject> items;
    private final String packageName;
    private final IInAppBillingService service;
    private final List<String> skus;

    public QueryStoreItemsTask(List<String> skus, IInAppBillingService service, String packageName, StoreItemsResultHandler handler) {
        if (skus == null) {
            throw new NullPointerException("skus");
        }
        if (service == null) {
            throw new NullPointerException("service");
        }
        if (packageName == null) {
            throw new NullPointerException("packageName");
        }
        if (handler == null) {
            throw new NullPointerException("handler");
        }
        this.skus = skus;
        this.service = service;
        this.packageName = packageName;
        this.handler = handler;
        this.items = new Hashtable<>();
    }

    @Override
    public void run() {
        int len = this.skus.size();
        for (int i = 0; i < len; i += 20) {
            List<String> skuRange = getRange(this.skus, i, i + 20);
            try {
                updateSkuDetails(skuRange, IABUtils.ITEM_TYPE_INAPP);
                updateSkuDetails(skuRange, IABUtils.ITEM_TYPE_SUBS);
            } catch (RequestFailedException ex) {
                this.handler.handleStoreItemsResult(new StoreItemsResult(ex));
                return;
            }
        }
        this.handler.handleStoreItemsResult(new StoreItemsResult(this.items, this.skus));
    }

    private static List<String> getRange(List<String> arr, int from, int to) {
        int arrLen = arr.size();
        int from2 = Math.max(0, Math.min(from, arrLen));
        int to2 = Math.max(from2, Math.min(to, arrLen));
        int len = to2 - from2;
        if (len != arrLen) {
            List<String> ret = new ArrayList<>(len);
            for (int i = from2; i < to2; i++) {
                ret.add(arr.get(i));
            }
            return ret;
        }
        return arr;
    }

    private void updateSkuDetails(List<String> skus, String type) throws RequestFailedException {
        ArrayList<String> skuList = new ArrayList<>(skus);
        Bundle querySkus = new Bundle();
        querySkus.putStringArrayList(IABUtils.GET_SKU_DETAILS_ITEM_LIST, skuList);
        try {
            Bundle skuDetails = this.service.getSkuDetails(3, this.packageName, type, querySkus);
            long response = IABUtils.getResponseCodeFromBundle(skuDetails);
            if (response != 0 || !skuDetails.containsKey(IABUtils.RESPONSE_GET_SKU_DETAILS_LIST)) {
                throw new RequestFailedException("getSkuDetails() Failed: " + IABUtils.getResponseDesc(response));
            }
            ArrayList<String> responseList = skuDetails.getStringArrayList(IABUtils.RESPONSE_GET_SKU_DETAILS_LIST);
            for (String thisResponse : responseList) {
                try {
                    JSONObject object = new JSONObject(thisResponse);
                    String sku = object.getString("productId");
                    this.items.put(sku, object);
                } catch (JSONException ex) {
                    String m = String.format("Failed to parse %s", thisResponse);
                    throw new RequestFailedException(m, ex);
                }
            }
        } catch (RemoteException ex2) {
            throw new RequestFailedException("getSkuDetails() failed", ex2);
        }
    }
}
