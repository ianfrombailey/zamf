package com.sessionm.cpi;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.util.Log;
import com.sessionm.core.Session;
import com.sessionm.json.JSONObject;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

public class PackageTrackingList {
    public static final String APP_KEY = "app_key";
    public static final String CLICK_TIME = "click_time";
    public static final String COUNT = "count";
    public static final String CPC_INFO = "cpc_info";
    public static final String ENGAGEMENT_ID = "engagementId";
    public static final String INSTALLED = "installed";
    private static final long PACKAGE_EXPIRATION_INTERVAL = 604800;
    public static final String PACKAGE_NAME = "pacakge_name";
    public static final String SCHEME = "scheme";
    public static final String TRANSACTION_ID = "id";

    public static void addPackage(Context context, JSONObject jSONObject) {
        if (jSONObject == null) {
            if (Log.isLoggable("SessionM.CPI", 6)) {
                Log.e("SessionM.CPI", "Package info was null for install tracking. Not tracking install.");
            }
            Session.getSession().logError("cpi-error", "Package info was null for install tracking. Not tracking install.", null);
            return;
        }
        JSONObject jSONObject2 = jSONObject.getJSONObject("cpc_info");
        String string = jSONObject2.getString("pacakge_name");
        if (string == null) {
            string = jSONObject2.getString("scheme");
            if (string == null) {
                if (Log.isLoggable("SessionM.CPI", 6)) {
                    Log.e("SessionM.CPI", "Package name was null for install tracking. Not tracking install.");
                }
                Session.getSession().logError("cpi-error", "Package name was null for install tracking. Not tracking install.", null);
                return;
            }
            jSONObject2.put("pacakge_name", string);
        }
        JSONObject currentPackageInfo = getCurrentPackageInfo(context, string);
        if (currentPackageInfo != null) {
            currentPackageInfo.put("click_time", System.currentTimeMillis());
            updatePackageInfo(context, string, currentPackageInfo);
            return;
        }
        if (isPackageInstalled(context, string)) {
            jSONObject2.put("installed", true);
            jSONObject2.put("count", false);
        }
        jSONObject2.put("click_time", System.currentTimeMillis());
        updatePackageInfo(context, string, jSONObject2);
    }

    public static void markPackageInstalled(Context context, String str) {
        JSONObject currentPackageInfo = getCurrentPackageInfo(context, str);
        if (currentPackageInfo != null) {
            currentPackageInfo.put("installed", true);
            updatePackageInfo(context, str, currentPackageInfo);
        }
    }

    public static void removePackage(Context context, String str) {
        try {
            SharedPreferences.Editor editorEdit = context.getSharedPreferences("com.sessionm.install", 0).edit();
            editorEdit.remove(str);
            editorEdit.commit();
        } catch (Exception e) {
            if (Log.isLoggable("SessionM.CPI", 6)) {
                Log.e("SessionM.CPI", "Error removing package from tracking list.", e);
            }
        }
    }

    public static List<JSONObject> getTrackingList(Context context) {
        ArrayList arrayList = new ArrayList();
        try {
            Map<String, ?> all = context.getSharedPreferences("com.sessionm.install", 0).getAll();
            for (String str : all.keySet()) {
                JSONObject jSONObjectCreate = JSONObject.create((String) all.get(str));
                if (System.currentTimeMillis() - jSONObjectCreate.getLong("click_time") > 604800) {
                    removePackage(context, str);
                } else {
                    if (isPackageInstalled(context, str)) {
                        jSONObjectCreate.put("installed", true);
                        markPackageInstalled(context, str);
                    }
                    arrayList.add(jSONObjectCreate);
                }
            }
        } catch (Exception e) {
            if (Log.isLoggable("SessionM.CPI", 6)) {
                Log.e("SessionM.CPI", "Exception retrieving tracking list.", e);
            }
        }
        return arrayList;
    }

    public static void updatePackageInfo(Context context, String str, JSONObject jSONObject) {
        try {
            SharedPreferences.Editor editorEdit = context.getSharedPreferences("com.sessionm.install", 0).edit();
            editorEdit.putString(str, jSONObject.toString());
            editorEdit.commit();
        } catch (Exception e) {
            if (Log.isLoggable("SessionM.CPI", 6)) {
                Log.e("SessionM.CPI", String.format("Exception updating tracking info for package.", str), e);
            }
        }
    }

    private static JSONObject getCurrentPackageInfo(Context context, String str) {
        try {
            return JSONObject.create(context.getSharedPreferences("com.sessionm.install", 0).getString(str, null));
        } catch (Exception e) {
            if (!Log.isLoggable("SessionM.CPI", 6)) {
                return null;
            }
            Log.e("SessionM.CPI", String.format("Exception getting current package info for package.", str), e);
            return null;
        }
    }

    public static void clearTrackingList(Context context) {
        try {
            SharedPreferences.Editor editorEdit = context.getSharedPreferences("com.sessionm.install", 0).edit();
            editorEdit.clear();
            editorEdit.commit();
        } catch (Exception e) {
            if (Log.isLoggable("SessionM.CPI", 6)) {
                Log.e("SessionM.CPI", "Exception clearing package install list.", e);
            }
        }
    }

    private static boolean isPackageInstalled(Context context, String str) {
        try {
            context.getPackageManager().getPackageInfo(str, 128);
            return true;
        } catch (PackageManager.NameNotFoundException e) {
            return false;
        }
    }

    public static JSONObject convertPackageInfoToRequestParams(JSONObject jSONObject) {
        JSONObject jSONObjectCreate = JSONObject.create();
        jSONObjectCreate.put("id", jSONObject.getString("engagementId"));
        jSONObjectCreate.put("count", jSONObject.getBoolean("count"));
        jSONObjectCreate.put("pacakge_name", jSONObject.getString("pacakge_name"));
        return jSONObjectCreate;
    }
}
