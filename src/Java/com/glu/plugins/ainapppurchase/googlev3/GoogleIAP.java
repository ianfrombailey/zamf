package com.glu.plugins.ainapppurchase.googlev3;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.ComponentName;
import android.content.ContentValues;
import android.content.Intent;
import android.content.IntentSender;
import android.content.ServiceConnection;
import android.content.SharedPreferences;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.os.Bundle;
import android.os.IBinder;
import android.os.RemoteException;
import android.text.TextUtils;
import android.util.Log;
import com.android.vending.billing.IInAppBillingService;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import com.glu.plugins.ainapppurchase.IAPType;
import com.glu.plugins.ainapppurchase.SandboxedPurchaseActivity;
import com.glu.plugins.ainapppurchase.utils.MiscUtils;
import com.glu.plugins.ainapppurchase.utils.PropertiesHelper;
import java.io.File;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Hashtable;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import org.json.JSONException;
import org.json.JSONObject;

public class GoogleIAP implements AInAppPurchase.IAP, StoreItemsResultHandler {
    private static final String LOG_TAG = "AInAppPurchase.GoogleIAPv3";
    public static final int REQUEST_CODE_PURCHASE = 1001;
    private static final String SHAREDPREF_BASE64_ENCODED_PUBLIC_KEY_KEY = "b64epk";
    private Activity currentActivity;
    private IInAppBillingService mService;
    private PropertiesHelper props;
    ServiceConnection mServiceConn = new ServiceConnection() {
        @Override
        public void onServiceDisconnected(ComponentName name) {
            GoogleIAP.log("onServiceDisconnected()");
            GoogleIAP.this.setService(null);
            AInAppPurchase.onConnectionStatusChanged(AInAppPurchase.IAP.IAP_RESPONSE_SUCCESS, false, null);
            try {
                GoogleIAP.this.getActivity().bindService(new Intent("com.android.vending.billing.InAppBillingService.BIND"), this, 1);
            } catch (RequestFailedException ex) {
                GoogleIAP.logE(ex);
            }
        }

        @Override
        public void onServiceConnected(ComponentName name, IBinder service) {
            GoogleIAP.log("onServiceConnected()");
            GoogleIAP.this.setService(IInAppBillingService.Stub.asInterface(service));
            try {
                int response = GoogleIAP.this.getService().isBillingSupported(3, GoogleIAP.this.getActivity().getPackageName(), IABUtils.ITEM_TYPE_INAPP);
                if (response != 0) {
                    GoogleIAP.logE("Billing not supported: " + IABUtils.getResponseDesc(response));
                    AInAppPurchase.onBillingSupported(false);
                } else {
                    AInAppPurchase.onBillingSupported(true);
                }
                int response2 = GoogleIAP.this.getService().isBillingSupported(3, GoogleIAP.this.getActivity().getPackageName(), IABUtils.ITEM_TYPE_SUBS);
                if (response2 != 0) {
                    GoogleIAP.logE("Subscriptions not supported: " + IABUtils.getResponseDesc(response2));
                    AInAppPurchase.onSubscriptionSupported(false);
                } else {
                    AInAppPurchase.onSubscriptionSupported(true);
                }
                AInAppPurchase.onConnectionStatusChanged(AInAppPurchase.IAP.IAP_RESPONSE_SUCCESS, true, null);
                GoogleIAP.this.consumer.consumeAllAsync();
            } catch (Exception e) {
                GoogleIAP.logE(e);
                AInAppPurchase.onConnectionStatusChanged(AInAppPurchase.IAP.IAP_RESPONSE_ERROR, true, e.getMessage());
            }
        }
    };
    private final Hashtable<String, JSONObject> storeItems = new Hashtable<>();
    private final Hashtable<String, IAPType> requestedSkuTypes = new Hashtable<>();
    private final ExecutorService threadPool = Executors.newCachedThreadPool();
    private final ItemConsumer consumer = new ItemConsumer();

    @Override
    public void init(Activity activity, String appKey, String dynamicPropertiesPath) {
        this.currentActivity = activity;
        SharedPreferences.Editor edit = AInAppPurchase.getSharedPreferences().edit();
        edit.putString(SHAREDPREF_BASE64_ENCODED_PUBLIC_KEY_KEY, appKey);
        edit.commit();
        try {
            boolean res = getActivity().bindService(new Intent("com.android.vending.billing.InAppBillingService.BIND"), this.mServiceConn, 1);
            if (!res) {
                String m = String.format("Unable to start service with action %s", "com.android.vending.billing.InAppBillingService.BIND");
                AInAppPurchase.onConnectionStatusChanged(AInAppPurchase.IAP.IAP_RESPONSE_ERROR, true, m);
            }
        } catch (RequestFailedException ex) {
            logE(ex);
        }
        this.props = new PropertiesHelper(activity, dynamicPropertiesPath == null ? null : new File(dynamicPropertiesPath));
    }

    @Override
    public void destroy() {
        if (this.mServiceConn != null) {
            try {
                getActivity().unbindService(this.mServiceConn);
            } catch (RequestFailedException ex) {
                logE(ex);
            }
        }
        this.threadPool.shutdown();
        try {
            this.threadPool.awaitTermination(10L, TimeUnit.SECONDS);
        } catch (InterruptedException ex2) {
            logE(ex2);
        }
    }

    @Override
    public void queryStoreItems(String[] skus) {
        try {
            IInAppBillingService service = getService();
            String packageName = getActivity().getPackageName();
            List<String> skuList = Arrays.asList(skus);
            QueryStoreItemsTask task = new QueryStoreItemsTask(skuList, service, packageName, this);
            this.threadPool.execute(task);
        } catch (RequestFailedException ex) {
            logE(ex);
            AInAppPurchase.onQueryStoreItemsResponseFailed(ex.getMessage());
        }
    }

    @Override
    public String getPrice(String sku) {
        return getInfo(sku, "price");
    }

    @Override
    public String getTitle(String sku) {
        return getInfo(sku, "title");
    }

    @Override
    public String getDescription(String sku) {
        return getInfo(sku, "description");
    }

    @Override
    public IAPType getType(String sku) {
        String type = getInfo(sku, "type");
        if (type.equals(IABUtils.ITEM_TYPE_INAPP)) {
            return adjustType(sku, IAPType.INAPPPURCHASE);
        }
        if (type.equals(IABUtils.ITEM_TYPE_SUBS)) {
            return IAPType.SUBSCRIPTION;
        }
        return IAPType.UNKNOWN;
    }

    public String getInfo(String sku, String key) {
        JSONObject jo = this.storeItems.get(sku);
        if (jo == null) {
            logE("Item details not available for " + sku);
            return "";
        }
        try {
            return jo.getString(key);
        } catch (JSONException e) {
            logE(e);
            return "";
        }
    }

    @Override
    public void requestPurchase(String sku, IAPType type, String developerPayload) {
        final String fSku = sku;
        final IAPType fType = type;
        final String fDeveloperPayload = developerPayload;
        try {
            final IInAppBillingService service = getService();
            this.requestedSkuTypes.put(sku, type);
            this.threadPool.execute(new Runnable() {
                @Override
                public void run() {
                    try {
                        GoogleIAP.this.consumer.consumeAll();
                        String itemType = IABUtils.ITEM_TYPE_INAPP;
                        if (fType == IAPType.SUBSCRIPTION) {
                            itemType = IABUtils.ITEM_TYPE_SUBS;
                        }
                        Bundle buyIntentBundle = service.getBuyIntent(3, GoogleIAP.this.getActivity().getPackageName(), fSku, itemType, fDeveloperPayload);
                        long response = IABUtils.getResponseCodeFromBundle(buyIntentBundle);
                        if (response != 0) {
                            String m = "getBuyIntent() Failed: " + IABUtils.getResponseDesc(response);
                            AInAppPurchase.onPurchaseFailed(m, fSku, fType, 0);
                        } else {
                            PendingIntent pendingIntent = (PendingIntent) buyIntentBundle.getParcelable(IABUtils.RESPONSE_BUY_INTENT);
                            Activity activity = GoogleIAP.this.getActivity();
                            IntentSender intentSender = pendingIntent.getIntentSender();
                            Intent intent = new Intent();
                            activity.startIntentSenderForResult(intentSender, 1001, intent, Integer.valueOf(0), Integer.valueOf(0),
                                Integer.valueOf(0));
                        }
                    } catch (Exception e) {
                        GoogleIAP.logE(e);
                        AInAppPurchase.onPurchaseFailed(e.getMessage(), fSku, fType, 0);
                    }
                }
            });
        } catch (RequestFailedException ex) {
            logE(ex);
            AInAppPurchase.onPurchaseFailed(ex.getMessage(), sku, type, 0);
        }
    }

    @Override
    public void confirm(String token, String sku, IAPType type) {
        log(String.format("confirm(sku=%s, token=%s, type=%s)", token, sku, type));
        if (type == IAPType.INAPPPURCHASE_UNMANAGED) {
            this.consumer.consumeAsync(token);
        }
    }

    @Override
    public void queryOwnedItems() {
        try {
            getService();
            this.threadPool.execute(new Runnable() {
                @Override
                public void run() {
                    try {
                        GoogleIAP.this.consumer.consumeAll();
                        String continueToken = null;
                        do {
                            Bundle ownedItems = GoogleIAP.this.getService().getPurchases(3, GoogleIAP.this.getActivity().getPackageName(), IABUtils.ITEM_TYPE_INAPP, continueToken);
                            continueToken = ownedItems.getString(IABUtils.INAPP_CONTINUATION_TOKEN);
                            HandleResponse(ownedItems, IAPType.INAPPPURCHASE);
                        } while (!TextUtils.isEmpty(continueToken));
                        String continueToken2 = null;
                        do {
                            Bundle ownedItems2 = GoogleIAP.this.getService().getPurchases(3, GoogleIAP.this.getActivity().getPackageName(), IABUtils.ITEM_TYPE_SUBS, continueToken2);
                            continueToken2 = ownedItems2.getString(IABUtils.INAPP_CONTINUATION_TOKEN);
                            HandleResponse(ownedItems2, IAPType.SUBSCRIPTION);
                        } while (!TextUtils.isEmpty(continueToken2));
                    } catch (Exception e) {
                        GoogleIAP.logE(e);
                    }
                }

                private void HandleResponse(Bundle ownedItems, IAPType type) throws RequestFailedException {
                    long response = IABUtils.getResponseCodeFromBundle(ownedItems);
                    if (response != 0 || !ownedItems.containsKey(IABUtils.RESPONSE_INAPP_ITEM_LIST) || !ownedItems.containsKey(IABUtils.RESPONSE_INAPP_PURCHASE_DATA_LIST) || !ownedItems.containsKey(IABUtils.RESPONSE_INAPP_SIGNATURE_LIST)) {
                        throw new RequestFailedException("Error querying owned items. Response: " + IABUtils.getResponseDesc(response));
                    }
                    ArrayList<String> purchaseDataList = ownedItems.getStringArrayList(IABUtils.RESPONSE_INAPP_PURCHASE_DATA_LIST);
                    ArrayList<String> signatureList = ownedItems.getStringArrayList(IABUtils.RESPONSE_INAPP_SIGNATURE_LIST);
                    GoogleIAP.log(String.format("Owned items (type=%s, count=%s)", type, Integer.valueOf(purchaseDataList.size())));
                    for (int i = 0; i < purchaseDataList.size(); i++) {
                        String purchaseData = purchaseDataList.get(i);
                        String signature = signatureList.get(i);
                        GoogleIAP.this.handleReceipt(purchaseData, signature, type, 1);
                    }
                }
            });
        } catch (RequestFailedException ex) {
            logE(ex);
        }
    }

    @Override
    public void onActivityResult(int requestCode, int resultCode, Intent data) {
        log("onActivityResult( " + requestCode + ", " + resultCode + ", " + data + ")");
        if (requestCode == 1001) {
            if (data == null) {
                AInAppPurchase.onPurchaseFailed("No intent", null, IAPType.UNKNOWN, 0);
                return;
            }
            int responseCode = IABUtils.getResponseCodeFromIntent(data);
            final String purchaseData = data.getStringExtra(IABUtils.RESPONSE_INAPP_PURCHASE_DATA);
            final String dataSignature = data.getStringExtra(IABUtils.RESPONSE_INAPP_SIGNATURE);
            if (resultCode == -1 && responseCode == 0 && purchaseData != null && dataSignature != null) {
                String sku = IABUtils.getValueFromJSON("productId", purchaseData);
                final IAPType type = this.requestedSkuTypes.get(sku);
                if (type == null || type == IAPType.UNKNOWN) {
                    AInAppPurchase.onPurchaseFailed("Unknown type", sku, type, 0);
                    return;
                } else {
                    this.threadPool.execute(new Runnable() {
                        @Override
                        public void run() {
                            GoogleIAP.this.handleReceipt(purchaseData, dataSignature, type, 0);
                        }
                    });
                    return;
                }
            }
            if (resultCode == -1) {
                AInAppPurchase.onPurchaseFailed("Purchase error - Response: " + IABUtils.getResponseDesc(responseCode), null, IAPType.UNKNOWN, 0);
                return;
            }
            if (resultCode == 0) {
                String m = "Purchase canceled - Response: " + IABUtils.getResponseDesc(responseCode);
                log(m);
                AInAppPurchase.onPurchaseCancelled(m, null, IAPType.UNKNOWN, 0);
            } else {
                String m2 = "Purchase failed - Result: " + resultCode + " Response: " + IABUtils.getResponseDesc(responseCode);
                logE(m2);
                AInAppPurchase.onPurchaseFailed(m2, null, IAPType.UNKNOWN, 0);
            }
        }
    }

    @Override
    public void handleStoreItemsResult(StoreItemsResult result) {
        if (result.getException() == null) {
            Hashtable<String, JSONObject> items = result.getItems();
            for (Map.Entry<String, JSONObject> e : items.entrySet()) {
                if (e.getValue() != null) {
                    this.storeItems.put(e.getKey(), e.getValue());
                }
            }
            AInAppPurchase.onQueryStoreItemsResponseSuccessful(result.getRequestedSkus());
            return;
        }
        String m = result.getException().getMessage();
        logE(m);
        AInAppPurchase.onQueryStoreItemsResponseFailed(m);
    }

    private void handleReceipt(String data, String signature, IAPType type, int flags) {
        log(String.format("handleReceipt (data=%s, signature=%s, type=%s, flags=%s)", data, signature, type, Integer.valueOf(flags)));
        String sku = null;
        try {
            JSONObject jo = new JSONObject(data);
            sku = jo.getString("productId");
            type = adjustType(sku, type);
            String token = IABUtils.getString(jo, "purchaseToken", null);
            String developerPayload = IABUtils.getString(jo, "developerPayload", null);
            int state = IABUtils.getInt(jo, "purchaseState", -1);
            if (state != 0) {
                String m = String.format("Unsupported purchase state %s", Integer.valueOf(state));
                AInAppPurchase.onPurchaseFailed(m, sku, type, flags);
                return;
            }
            String base64EncodedPublicKey = AInAppPurchase.getSharedPreferences().getString(SHAREDPREF_BASE64_ENCODED_PUBLIC_KEY_KEY, null);
            if (base64EncodedPublicKey == null) {
                AInAppPurchase.onPurchaseFailed("Google IAP has not been initialized.", sku, type, flags);
            } else if (Security.verifyPurchase(base64EncodedPublicKey, data, signature)) {
                AInAppPurchase.onReceiptPending(token, sku, developerPayload, data, signature, type, flags);
            } else {
                AInAppPurchase.onReceiptRejected(token, sku, developerPayload, data, signature, type, flags);
            }
        } catch (JSONException e) {
            logE(e);
            AInAppPurchase.onPurchaseFailed("Failed to parse purchase data.", sku, type, flags);
        }
    }

    private IAPType adjustType(String sku, IAPType type) {
        List<String> skus = new ArrayList<>();
        skus.add(sku);
        List<IAPType> types = new ArrayList<>();
        types.add(type);
        return MiscUtils.adjustTypes(this.props, skus, types).get(0);
    }

    private Activity getActivity() throws RequestFailedException {
        return this.currentActivity;
    }

    private IInAppBillingService getService() throws RequestFailedException {
        IInAppBillingService ret = this.mService;
        if (ret == null) {
            throw new RequestFailedException("Not connected to service");
        }
        return ret;
    }

    private void setService(IInAppBillingService service) {
        this.mService = service;
    }

    private static void log(String msg) {
        if (AInAppPurchase.DEBUG) {
            Log.d(LOG_TAG, msg);
        }
    }

    private static void logE(String msg) {
        if (AInAppPurchase.DEBUG) {
            Log.e(LOG_TAG, msg);
        }
    }

    private static void logE(Exception ex) {
        if (AInAppPurchase.DEBUG) {
            ex.printStackTrace();
        }
    }

    private class ItemConsumer {
        private static final String UnconsumedTable = "unconsumed";
        private final Runnable consumeRunnable;
        private Future<?> consumeTask;
        private final Object taskLock = new Object();
        private final SQLiteDatabase db = AInAppPurchase.getDatabase();
        private final String[] tokenColumn = {SandboxedPurchaseActivity.TOKEN_EXTRA};

        public ItemConsumer() {
            this.consumeRunnable = new Runnable() {
                @Override
                public void run() {
                    try {
                        ItemConsumer.this.consumePendingItems();
                    } catch (RequestFailedException ex) {
                        GoogleIAP.logE(ex);
                    }
                }
            };
        }

        protected void finalize() {
            this.db.close();
        }

        public void consume(String token) throws RequestFailedException {
            ContentValues values = new ContentValues();
            values.put(SandboxedPurchaseActivity.TOKEN_EXTRA, token);
            this.db.insertWithOnConflict(UnconsumedTable, null, values, 4);
            consumeImpl(token);
            deleteToken(token);
        }

        public void consumeAsync(String token) {
            final String fToken = token;
            GoogleIAP.this.threadPool.execute(new Runnable() {
                @Override
                public void run() {
                    try {
                        ItemConsumer.this.consume(fToken);
                    } catch (RequestFailedException ex) {
                        GoogleIAP.logE(ex);
                    }
                }
            });
        }

        public void consumeAll() throws RequestFailedException {
            try {
                waitForPendingTask();
                consumePendingItems();
            } catch (InterruptedException ex) {
                throw new RequestFailedException(ex);
            } catch (ExecutionException ex2) {
                throw new RequestFailedException(ex2);
            }
        }

        public void consumeAllAsync() {
            try {
                waitForPendingTask();
            } catch (Exception ex) {
                GoogleIAP.logE(ex);
            }
            if (hasUnconsumedTokens()) {
                synchronized (this.taskLock) {
                    this.consumeTask = GoogleIAP.this.threadPool.submit(this.consumeRunnable);
                }
            }
        }

        private void consumeImpl(String token) throws RequestFailedException {
            GoogleIAP.log(String.format("consume %s", token));
            try {
                int response = GoogleIAP.this.getService().consumePurchase(3, GoogleIAP.this.getActivity().getPackageName(), token);
                switch (response) {
                    case 0:
                        GoogleIAP.log(String.format("Consumed %s", token));
                        return;
                    case 5:
                        GoogleIAP.log(String.format("Developer error %s", token));
                        return;
                    case 6:
                        if (token.equals("inapp:com.glu.plugins.InAppPurchase:android.test.refunded")) {
                            GoogleIAP.log(String.format("Error %s, ignore token %s", Integer.valueOf(response), token));
                            return;
                        }
                        break;
                    case 8:
                        GoogleIAP.log(String.format("Don't own %s", token));
                        return;
                }
                String m = String.format("Unable to consume %s. Response: %s", token, IABUtils.getResponseDesc(response));
                throw new RequestFailedException(m);
            } catch (RemoteException ex) {
                String m2 = String.format("Unable to consume %s. Remote exception %s", token, ex.getMessage());
                throw new RequestFailedException(m2);
            }
        }

        private void waitForPendingTask() throws ExecutionException, InterruptedException {
            synchronized (this.taskLock) {
                if (this.consumeTask != null) {
                    this.consumeTask.get();
                    this.consumeTask = null;
                }
            }
        }

        private void consumePendingItems() throws RequestFailedException {
            Cursor c = this.db.query(UnconsumedTable, this.tokenColumn, null, null, null, null, null);
            try {
                while (c.moveToNext()) {
                    String token = c.getString(0);
                    consumeImpl(token);
                    deleteToken(token);
                }
            } finally {
                c.close();
            }
        }

        private boolean hasUnconsumedTokens() {
            Cursor c = this.db.query(UnconsumedTable, this.tokenColumn, null, null, null, null, null, "1");
            try {
                return c.moveToFirst();
            } finally {
                c.close();
            }
        }

        private void deleteToken(String token) {
            GoogleIAP.log(String.format("Delete token %s", token));
            this.db.delete(UnconsumedTable, "token=?", new String[]{token});
        }
    }
}
