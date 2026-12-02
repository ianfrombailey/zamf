package com.glu.plugins.ainapppurchase.googlev3;

import android.content.Intent;
import android.os.Bundle;
import android.util.Log;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import org.json.JSONException;
import org.json.JSONObject;

public class IABUtils {
    public static final int BILLING_RESPONSE_RESULT_BILLING_UNAVAILABLE = 3;
    public static final int BILLING_RESPONSE_RESULT_DEVELOPER_ERROR = 5;
    public static final int BILLING_RESPONSE_RESULT_ERROR = 6;
    public static final int BILLING_RESPONSE_RESULT_ITEM_ALREADY_OWNED = 7;
    public static final int BILLING_RESPONSE_RESULT_ITEM_NOT_OWNED = 8;
    public static final int BILLING_RESPONSE_RESULT_ITEM_UNAVAILABLE = 4;
    public static final int BILLING_RESPONSE_RESULT_OK = 0;
    public static final int BILLING_RESPONSE_RESULT_USER_CANCELED = 1;
    public static final String GET_SKU_DETAILS_ITEM_LIST = "ITEM_ID_LIST";
    public static final String GET_SKU_DETAILS_ITEM_TYPE_LIST = "ITEM_TYPE_LIST";
    public static final String INAPP_CONTINUATION_TOKEN = "INAPP_CONTINUATION_TOKEN";
    public static final String ITEM_TYPE_INAPP = "inapp";
    public static final String ITEM_TYPE_SUBS = "subs";
    public static final String RESPONSE_BUY_INTENT = "BUY_INTENT";
    public static final String RESPONSE_CODE = "RESPONSE_CODE";
    public static final String RESPONSE_GET_SKU_DETAILS_LIST = "DETAILS_LIST";
    public static final String RESPONSE_INAPP_ITEM_LIST = "INAPP_PURCHASE_ITEM_LIST";
    public static final String RESPONSE_INAPP_PURCHASE_DATA = "INAPP_PURCHASE_DATA";
    public static final String RESPONSE_INAPP_PURCHASE_DATA_LIST = "INAPP_PURCHASE_DATA_LIST";
    public static final String RESPONSE_INAPP_SIGNATURE = "INAPP_DATA_SIGNATURE";
    public static final String RESPONSE_INAPP_SIGNATURE_LIST = "INAPP_DATA_SIGNATURE_LIST";

    public static String getResponseDesc(long code) {
        String[] msgs = "0:OK/1:User Canceled/2:Unknown/3:Billing Unavailable/4:Item unavailable/5:Developer Error/6:Error/7:Item Already Owned/8:Item not owned".split("/");
        return (code < 0 || code >= ((long) msgs.length)) ? String.valueOf(code) + ":Unknown" : msgs[(int) code];
    }

    public static int getResponseCodeFromBundle(Bundle b) {
        Object o = b.get("RESPONSE_CODE");
        if (o == null) {
            Log("Bundle with null response code, assuming OK (known issue)");
            return 0;
        }
        if (o instanceof Integer) {
            return ((Integer) o).intValue();
        }
        if (o instanceof Long) {
            return (int) ((Long) o).longValue();
        }
        LogE("Unexpected type for bundle response code.");
        LogE(o.getClass().getName());
        throw new RuntimeException("Unexpected type for bundle response code: " + o.getClass().getName());
    }

    public static int getResponseCodeFromIntent(Intent i) {
        Object o = i.getExtras().get("RESPONSE_CODE");
        if (o == null) {
            LogE("Intent with no response code, assuming OK (known issue)");
            return 0;
        }
        if (o instanceof Integer) {
            return ((Integer) o).intValue();
        }
        if (o instanceof Long) {
            return (int) ((Long) o).longValue();
        }
        LogE("Unexpected type for intent response code.");
        LogE(o.getClass().getName());
        throw new RuntimeException("Unexpected type for intent response code: " + o.getClass().getName());
    }

    public static String getValueFromJSON(String key, String json) {
        try {
            JSONObject jo = new JSONObject(json);
            if (jo.has(key)) {
                return jo.getString(key);
            }
            return null;
        } catch (JSONException e) {
            e.printStackTrace();
            return null;
        }
    }

    public static String getString(JSONObject jo, String key, String def) {
        if (jo.has(key)) {
            try {
                return jo.getString(key);
            } catch (JSONException ex) {
                ex.printStackTrace();
                return def;
            }
        }
        return def;
    }

    public static int getInt(JSONObject jo, String key, int def) {
        if (jo.has(key)) {
            try {
                return jo.getInt(key);
            } catch (JSONException ex) {
                ex.printStackTrace();
                return def;
            }
        }
        return def;
    }

    private static void Log(String msg) {
        if (AInAppPurchase.DEBUG) {
            Log.d("AInAppPurchase.IABUtils", msg);
        }
    }

    private static void LogE(String msg) {
        if (AInAppPurchase.DEBUG) {
            Log.e("AInAppPurchase.IABUtils", msg);
        }
    }
}
