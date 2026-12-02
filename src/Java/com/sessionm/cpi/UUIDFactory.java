package com.sessionm.cpi;

import android.content.Context;
import android.content.SharedPreferences;
import android.provider.Settings;
import android.telephony.TelephonyManager;
import android.util.Log;
import java.util.UUID;

public class UUIDFactory {
    private static final String PREFS_DEVICE_ID = "device_id";
    private static final String PREFS_FILE = "device_id.xml";
    private static final String TAG = "SessionM.CPI";
    private static String uuid;

    public static synchronized String getDeviceUUID(Context context) {
        String str;
        if (uuid != null) {
            str = uuid;
        } else {
            SharedPreferences sharedPreferences = context.getSharedPreferences("device_id.xml", 0);
            String string = sharedPreferences.getString("device_id", null);
            if (string != null) {
                uuid = string;
            } else {
                String string2 = Settings.Secure.getString(context.getContentResolver(), "android_id");
                if (!"9774d56d682e549c".equals(string2)) {
                    uuid = string2;
                } else if (context.getPackageManager().checkPermission("android.permission.READ_PHONE_STATE", context.getPackageName()) == 0) {
                    uuid = ((TelephonyManager) context.getSystemService(Context.TELEPHONY_SERVICE)).getDeviceId();
                } else if (Log.isLoggable("SessionM.CPI", 5)) {
                    Log.w("SessionM.CPI", "Permission android.permission.READ_PHONE_STATE has not been defined in the manifest.");
                }
                if (uuid == null) {
                    uuid = UUID.randomUUID().toString();
                }
                sharedPreferences.edit().putString("device_id", uuid).commit();
            }
            str = uuid;
        }
        return str;
    }
}
