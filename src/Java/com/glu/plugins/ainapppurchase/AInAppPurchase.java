package com.glu.plugins.ainapppurchase;

import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.database.sqlite.SQLiteOpenHelper;
import android.os.Environment;
import android.util.Log;
import com.glu.plugins.ainapppurchase.amazon.AmazonIAP;
import com.glu.plugins.ainapppurchase.googlev3.GoogleIAP;
import com.glu.plugins.ainapppurchase.tstore.TStoreIAP;
import java.io.File;
import java.util.List;

public class AInAppPurchase {
    public static boolean DEBUG = false;
    private static final String SHAREDPREF_NAME = "aiap";
    private static final String VERSION = "2.1.1";
    private static IAPEnvironment gameEnvironment;
    private static IAP iap;
    private static SharedPreferences sprefs;
    private static SQLiteOpenHelper sqlOpenHelper;

    public interface IAP {
        public static final String IAP_RESPONSE_ERROR = "error";
        public static final String IAP_RESPONSE_REJECTED = "reject";
        public static final String IAP_RESPONSE_SUCCESS = "success";
        public static final String IAP_RESPONSE_USER_CANCELED = "cancel";

        void confirm(String str, String str2, IAPType iAPType);

        void destroy();

        String getDescription(String str);

        String getPrice(String str);

        String getTitle(String str);

        IAPType getType(String str);

        void init(Activity activity, String str, String str2);

        void onActivityResult(int i, int i2, Intent intent);

        void queryOwnedItems();

        void queryStoreItems(String[] strArr);

        void requestPurchase(String str, IAPType iAPType, String str2);
    }

    public static void init(IAPEnvironment gameEnviornment, String type, boolean debug, String appKey, String dynamicPropertiesPath) {
        gameEnvironment = gameEnviornment;
        getSharedPreferences();
        if (debug || new File(Environment.getExternalStorageDirectory().toString() + "/.gludebug").exists()) {
            DEBUG = true;
        }
        log("init( " + type + ", " + debug + " )");
        log("AInAppPurchase Version: 2.1.1");
        Activity context = gameEnvironment.currentActivity();
        sqlOpenHelper = new InAppPurchaseOpenHelper(context);
        if (DEBUG) {
            logDatabase();
        }
        if (type.equalsIgnoreCase("google")) {
            iap = new GoogleIAP();
        } else if (type.equalsIgnoreCase("amazon")) {
            iap = new AmazonIAP();
        } else if (type.equalsIgnoreCase("tstore")) {
            iap = new TStoreIAP();
        }
        if (iap != null) {
            iap.init(context, appKey, dynamicPropertiesPath);
        }
    }

    public static void destroy() {
        log("destroy()");
        if (iap != null) {
            iap.destroy();
        }
        if (sqlOpenHelper != null) {
            sqlOpenHelper.close();
        }
    }

    public static void queryStoreItems(boolean junk, String[] skus) {
        log("queryStoreItems( skus )");
        if (DEBUG) {
            for (int i = 0; i < skus.length; i++) {
                log("sku[" + i + "] " + skus[i]);
            }
        }
        if (iap != null) {
            iap.queryStoreItems(skus);
        }
    }

    public static String getPrice(String sku) {
        String ret = null;
        if (iap != null) {
            ret = iap.getPrice(sku);
        }
        return ret != null ? ret : "";
    }

    public static String getTitle(String sku) {
        String ret = null;
        if (iap != null) {
            ret = iap.getTitle(sku);
        }
        return ret != null ? ret : "";
    }

    public static String getDescription(String sku) {
        String ret = null;
        if (iap != null) {
            ret = iap.getDescription(sku);
        }
        return ret != null ? ret : "";
    }

    public static int getType(String sku) {
        IAPType ret = IAPType.UNKNOWN;
        if (iap != null) {
            ret = iap.getType(sku);
        }
        return ret.toInt();
    }

    public static void requestPurchase(String sku) {
        requestPurchase(sku, IAPType.INAPPPURCHASE.toInt(), null);
    }

    public static void requestPurchase(String sku, int type, String developerPayload) {
        IAPType iapType = IAPType.fromInt(type);
        String m = String.format("requestPurchase( %s, %s, %s )", sku, iapType, developerPayload);
        log(m);
        if (iap != null) {
            iap.requestPurchase(sku, iapType, developerPayload);
        } else {
            onPurchaseFailed("IAP is not initialized", sku, iapType, 0);
        }
    }

    public static void requestSandboxedPurchase(String sku, int type, String developerPayload) {
        IAPType iapType = IAPType.fromInt(type);
        String m = String.format("requestPurchase( %s, %s, %s )", sku, iapType, developerPayload);
        log(m);
        Activity currentActivity = gameEnvironment.currentActivity();
        Intent in = new Intent(currentActivity, SandboxedPurchaseActivity.class);
        in.putExtra(SandboxedPurchaseActivity.SKU_EXTRA, sku);
        in.putExtra(SandboxedPurchaseActivity.DEVELOPER_PAYLOAD_EXTRA, developerPayload);
        in.putExtra("type", iapType.toInt());
        currentActivity.startActivityForResult(in, SandboxedPurchaseActivity.REQUEST_CODE_PURCHASE);
    }

    public static void confirm(String token, String sku, IAPType type) {
        log(String.format("confirm (token=%s, sku=%s, type=%s)", token, sku, type));
        if (iap != null) {
            iap.confirm(token, sku, type);
        }
    }

    public static void confirm(String token, String sku, int type) {
        IAPType iapType = IAPType.fromInt(type);
        confirm(token, sku, iapType);
    }

    public static void queryOwnedItems() {
        log("queryOwnedItems()");
        if (iap != null) {
            iap.queryOwnedItems();
        }
    }

    public static void onActivityResult(int requestCode, int resultCode, Intent data) {
        log("onActivityResult( " + requestCode + ", " + resultCode + ", " + (data == null ? "null" : data.getAction()) + " )");
        switch (requestCode) {
            case 1001:
                if (iap != null) {
                    iap.onActivityResult(requestCode, resultCode, data);
                }
                break;
            case SandboxedPurchaseActivity.REQUEST_CODE_PURCHASE /* 2345 */:
                IAPType type = IAPType.fromInt(data.getIntExtra("type", 0));
                String sku = data.getStringExtra(SandboxedPurchaseActivity.SKU_EXTRA);
                if (!DEBUG) {
                    logE("Sandboxed item in release");
                    onPurchaseFailed("Sandboxed item in release", sku, type, 2);
                } else {
                    String message = data.getStringExtra("message");
                    if (resultCode == 0) {
                        onReceiptPending(data.getStringExtra(SandboxedPurchaseActivity.TOKEN_EXTRA), sku, data.getStringExtra(SandboxedPurchaseActivity.DEVELOPER_PAYLOAD_EXTRA), data.getStringExtra("data"), data.getStringExtra(SandboxedPurchaseActivity.SIGNATURE_EXTRA), type, 2);
                    } else if (resultCode == 1) {
                        onPurchaseCancelled(message, sku, type, 2);
                    } else {
                        onPurchaseFailed(message, sku, type, 2);
                    }
                }
                break;
        }
    }

    public static SharedPreferences getSharedPreferences() {
        if (sprefs == null && gameEnvironment.currentActivity() != null) {
            sprefs = gameEnvironment.currentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
        }
        return sprefs;
    }

    public static SQLiteDatabase getDatabase() {
        return sqlOpenHelper.getWritableDatabase();
    }

    public static void onBillingSupported(boolean supported) {
        gameEnvironment.onBillingSupported(supported);
    }

    public static void onSubscriptionSupported(boolean supported) {
        gameEnvironment.onSubscriptionSupported(supported);
    }

    public static void onGetUserIdResponse(String response) {
        gameEnvironment.onGetUserIdResponse(response);
    }

    public static void onConnectionStatusChanged(String code, boolean connecting, String message) {
        gameEnvironment.onConnectionStatusChanged(code, connecting, message);
    }

    public static void onReceiptPending(String token, String sku, String developerPayload, String data, String signature, IAPType type, int flags) {
        gameEnvironment.onReceiptPending(token, sku, developerPayload, data, signature, type, flags);
    }

    public static void onReceiptRejected(String token, String sku, String developerPayload, String data, String signature, IAPType type, int flags) {
        logE(String.format("onReceiptRejected %s", notNull(sku)));
        gameEnvironment.onReceiptRejected(token, sku, developerPayload, data, signature, type, flags);
    }

    public static void onPurchaseCancelled(String message, String sku, IAPType type, int flags) {
        gameEnvironment.onPurchaseCancelled(message, sku, type, flags);
    }

    public static void onPurchaseFailed(String message, String sku, IAPType type, int flags) {
        logE(String.format("onPurchaseFailed %s: %s", notNull(sku), notNull(message)));
        gameEnvironment.onPurchaseFailed(message, sku, type, flags);
    }

    public static void onQueryStoreItemsResponseSuccessful(List<String> skus) {
        gameEnvironment.onQueryStoreItemsResponseSuccessful(skus);
    }

    public static void onQueryStoreItemsResponseFailed(String message) {
        gameEnvironment.onQueryStoreItemsResponseFailed(message);
    }

    public static void log(String msg) {
        if (DEBUG) {
            Log.d("AInAppPurchase", msg);
        }
    }

    public static void logE(String msg) {
        if (DEBUG) {
            Log.e("AInAppPurchase", msg);
        }
    }

    private static String notNull(String s) {
        return s != null ? s : "";
    }

    private static void logDatabase() {
        log("Log database");
        SQLiteDatabase db = getDatabase();
        log("table=unsconsumed");
        Cursor c = db.query("unconsumed", null, null, null, null, null, null);
        while (c.moveToNext()) {
            int id = c.getInt(0);
            String token = c.getString(1);
            log(String.format("id=%s, token=%s", Integer.valueOf(id), token));
        }
        db.close();
    }
}
