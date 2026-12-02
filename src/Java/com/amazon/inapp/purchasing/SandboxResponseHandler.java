package com.amazon.inapp.purchasing;

import android.content.Context;
import android.content.Intent;
import android.util.Log;
import java.text.ParseException;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import org.json.JSONArray;
import org.json.JSONObject;

final class SandboxResponseHandler implements ResponseHandler {
    private static final String TAG = "SandboxResponseHandler";
    private final HandlerAdapter _handler = HandlerManager.getMainHandlerAdapter();

    SandboxResponseHandler() {
    }

    private Item getItem(String str, JSONObject jSONObject) {
        return new Item(str, jSONObject.optString("price"), Item.ItemType.valueOf(jSONObject.optString("itemType")), jSONObject.optString("title"), jSONObject.optString("description"), jSONObject.optString("smallIconUrl"));
    }

    private ItemDataResponse getItemDataResponse(Intent intent) {
        ItemDataResponse.ItemDataRequestStatus status = ItemDataResponse.ItemDataRequestStatus.FAILED;
        String requestId = null;
        HashSet hashSet = null;
        HashMap map = null;
        try {
            JSONObject jSONObject = new JSONObject(intent.getStringExtra("itemDataOutput"));
            requestId = jSONObject.optString("requestId");
            status = ItemDataResponse.ItemDataRequestStatus.valueOf(jSONObject.optString("status"));
            if (status != ItemDataResponse.ItemDataRequestStatus.FAILED) {
                hashSet = new HashSet();
                map = new HashMap();
                JSONArray jSONArrayOptJSONArray = jSONObject.optJSONArray("unavailableSkus");
                if (jSONArrayOptJSONArray != null) {
                    for (int i = 0; i < jSONArrayOptJSONArray.length(); i++) {
                        hashSet.add(jSONArrayOptJSONArray.getString(i));
                    }
                }
                JSONObject jSONObjectOptJSONObject = jSONObject.optJSONObject("items");
                if (jSONObjectOptJSONObject != null) {
                    Iterator<String> itKeys = jSONObjectOptJSONObject.keys();
                    while (itKeys.hasNext()) {
                        String next = itKeys.next();
                        map.put(next, getItem(next, jSONObjectOptJSONObject.optJSONObject(next)));
                    }
                }
            }
        } catch (Exception e) {
            Log.e(TAG, "Error parsing item data output", e);
        }
        return new ItemDataResponse(requestId, hashSet, status, map);
    }

    private PurchaseResponse getPurchaseResponse(Intent intent) {
        PurchaseResponse.PurchaseRequestStatus status = PurchaseResponse.PurchaseRequestStatus.FAILED;
        String requestId = null;
        String userId = null;
        Receipt receipt = null;
        try {
            JSONObject jSONObject = new JSONObject(intent.getStringExtra("purchaseOutput"));
            requestId = jSONObject.optString("requestId");
            userId = jSONObject.optString("userId");
            status = PurchaseResponse.PurchaseRequestStatus.valueOf(jSONObject.optString("purchaseStatus"));
            JSONObject jSONObjectOptJSONObject = jSONObject.optJSONObject("receipt");
            if (jSONObjectOptJSONObject != null) {
                receipt = getReceipt(jSONObjectOptJSONObject);
            }
        } catch (Exception e) {
            Log.e(TAG, "Error parsing purchase output", e);
        }
        return new PurchaseResponse(requestId, userId, receipt, status);
    }

    private PurchaseUpdatesResponse getPurchaseUpdatesResponse(Intent intent) {
        PurchaseUpdatesResponse.PurchaseUpdatesRequestStatus status = PurchaseUpdatesResponse.PurchaseUpdatesRequestStatus.FAILED;
        String requestId = null;
        String userId = null;
        HashSet receipts = null;
        HashSet revokedSkus = null;
        String offset = null;
        boolean isMore = false;
        try {
            JSONObject jSONObject = new JSONObject(intent.getStringExtra("purchaseUpdatesOutput"));
            requestId = jSONObject.optString("requestId");
            status = PurchaseUpdatesResponse.PurchaseUpdatesRequestStatus.valueOf(jSONObject.optString("status"));
            offset = jSONObject.optString("offset");
            isMore = jSONObject.optBoolean("isMore");
            userId = jSONObject.optString("userId");
            if (status == PurchaseUpdatesResponse.PurchaseUpdatesRequestStatus.SUCCESSFUL) {
                receipts = new HashSet();
                revokedSkus = new HashSet();
                JSONArray jSONArrayOptJSONArray = jSONObject.optJSONArray("receipts");
                if (jSONArrayOptJSONArray != null) {
                    for (int i = 0; i < jSONArrayOptJSONArray.length(); i++) {
                        receipts.add(getReceipt(jSONArrayOptJSONArray.optJSONObject(i)));
                    }
                }
                JSONArray jSONArrayOptJSONArray2 = jSONObject.optJSONArray("revokedSkus");
                if (jSONArrayOptJSONArray2 != null) {
                    for (int i2 = 0; i2 < jSONArrayOptJSONArray2.length(); i2++) {
                        revokedSkus.add(jSONArrayOptJSONArray2.getString(i2));
                    }
                }
            }
        } catch (Exception e) {
            Log.e(TAG, "Error parsing purchase updates output", e);
        }
        return new PurchaseUpdatesResponse(requestId, userId, status, receipts, revokedSkus, Offset.fromString(offset), isMore);
    }

    private Receipt getReceipt(JSONObject jSONObject) throws ParseException {
        SubscriptionPeriod subscriptionPeriod;
        Date date = null;
        String strOptString = jSONObject.optString("sku");
        Item.ItemType itemTypeValueOf = Item.ItemType.valueOf(jSONObject.optString("itemType"));
        JSONObject jSONObjectOptJSONObject = jSONObject.optJSONObject("subscripionPeriod");
        if (itemTypeValueOf == Item.ItemType.SUBSCRIPTION) {
            SimpleDateFormat simpleDateFormat = new SimpleDateFormat("MM/dd/yyyy HH:mm:ss");
            Date date2 = simpleDateFormat.parse(jSONObjectOptJSONObject.optString("startTime"));
            String strOptString2 = jSONObjectOptJSONObject.optString("endTime");
            if (strOptString2 != null && strOptString2.length() != 0) {
                date = simpleDateFormat.parse(strOptString2);
            }
            subscriptionPeriod = new SubscriptionPeriod(date2, date);
        } else {
            subscriptionPeriod = null;
        }
        return new Receipt(strOptString, itemTypeValueOf, false, subscriptionPeriod, jSONObject.optString("token"));
    }

    private GetUserIdResponse getUserIdResponse(Intent intent) {
        GetUserIdResponse.GetUserIdRequestStatus status = GetUserIdResponse.GetUserIdRequestStatus.FAILED;
        String requestId = null;
        String userId = null;
        try {
            JSONObject jSONObject = new JSONObject(intent.getStringExtra("userOutput"));
            requestId = jSONObject.optString("requestId");
            status = GetUserIdResponse.GetUserIdRequestStatus.valueOf(jSONObject.optString("status"));
            if (status == GetUserIdResponse.GetUserIdRequestStatus.SUCCESSFUL) {
                userId = jSONObject.optString("userId");
            }
        } catch (Exception e) {
            Log.e(TAG, "Error parsing userid output", e);
        }
        return new GetUserIdResponse(requestId, status, userId);
    }

    private void handlePurchaseUpdatesResponse(Intent intent) {
        final PurchaseUpdatesResponse response = getPurchaseUpdatesResponse(intent);
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                if (Logger.isTraceOn()) {
                    Logger.trace("SandboxResponseHandler", "Running Runnable for purchaseUpdatesResponse with requestId: " + response.getRequestId());
                }
                PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
                if (purchasingObserver != null) {
                    purchasingObserver.onPurchaseUpdatesResponse(response);
                }
            }
        });
    }

    private void handleItemDataResponse(Intent intent) {
        final ItemDataResponse response = getItemDataResponse(intent);
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                if (Logger.isTraceOn()) {
                    Logger.trace("SandboxResponseHandler", "Running Runnable for itemDataResponse with requestId: " + response.getRequestId());
                }
                PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
                if (purchasingObserver != null) {
                    purchasingObserver.onItemDataResponse(response);
                }
            }
        });
    }

    private void handleUserIdResponse(Intent intent) {
        final GetUserIdResponse response = getUserIdResponse(intent);
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                if (Logger.isTraceOn()) {
                    Logger.trace("SandboxResponseHandler", "Running Runnable for userIdResponse with requestId: " + response.getRequestId());
                }
                PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
                if (purchasingObserver != null) {
                    purchasingObserver.onGetUserIdResponse(response);
                }
            }
        });
    }

    private void handlePurchaseResponse(Intent intent) {
        final PurchaseResponse response = getPurchaseResponse(intent);
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                if (Logger.isTraceOn()) {
                    Logger.trace("SandboxResponseHandler", "Running Runnable for purchaseResponse with requestId: " + response.getRequestId());
                }
                PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
                if (purchasingObserver != null) {
                    purchasingObserver.onPurchaseResponse(response);
                }
            }
        });
    }

    @Override
    public void handleResponse(Context context, Intent intent) {
        if (Logger.isTraceOn()) {
            Logger.trace("SandboxResponseHandler", "handleResponse");
        }
        try {
            String string = intent.getExtras().getString("responseType");
            if (string.equalsIgnoreCase("com.amazon.testclient.iap.purchase")) {
                handlePurchaseResponse(intent);
                return;
            }
            if (string.equalsIgnoreCase("com.amazon.testclient.iap.appUserId")) {
                handleUserIdResponse(intent);
            } else if (string.equalsIgnoreCase("com.amazon.testclient.iap.itemData")) {
                handleItemDataResponse(intent);
            } else if (string.equalsIgnoreCase("com.amazon.testclient.iap.purchaseUpdates")) {
                handlePurchaseUpdatesResponse(intent);
            }
        } catch (Exception e) {
            Log.e("SandboxResponseHandler", "Error handling response.", e);
        }
    }
}
