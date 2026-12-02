package com.sessionm.cpi;

import android.content.Context;
import android.net.wifi.WifiManager;
import android.provider.Settings;
import android.telephony.TelephonyManager;
import android.util.Log;
import com.sessionm.core.Session;
import java.security.MessageDigest;

public class CPIHelper {
    private static final String CHAR_SET = "iso-8859-1";
    private static final String SHA1_ALGORITHM = "SHA-1";
    public static final String TAG = "SessionM.CPI";

    public static String retreiveDeviceId(String str, String str2) {
        WifiManager wifiManager;
        String deviceId;
        String macAddress = "";
        if (str == null || str.length() == 0) {
            if (!Log.isLoggable("SessionM.CPI", 6)) {
                return "";
            }
            Log.e("SessionM.CPI", "type was not provided for getSystemIdentifiers call!");
            return "";
        }
        if (str2 == null || str2.length() == 0) {
            str2 = "none";
        }
        Context applicationContext = Session.getSession().getApplicationContext();
        if (str.equalsIgnoreCase("androidimei")) {
            int iCheckPermission = applicationContext.getPackageManager().checkPermission("android.permission.READ_PHONE_STATE", applicationContext.getPackageName());
            TelephonyManager telephonyManager = (TelephonyManager) applicationContext.getSystemService(Context.TELEPHONY_SERVICE);
            if (iCheckPermission != 0) {
                deviceId = "";
            } else {
                deviceId = telephonyManager.getDeviceId();
            }
            macAddress = deviceId;
        } else if (str.equalsIgnoreCase("hashedIdentifier")) {
            macAddress = UUIDFactory.getDeviceUUID(applicationContext);
        } else if (str.equalsIgnoreCase("odin")) {
            macAddress = hashedString(Settings.System.getString(applicationContext.getContentResolver(), "android_id"), "SHA-1");
        } else if (str.equalsIgnoreCase("androiddeviceid")) {
            macAddress = Settings.System.getString(applicationContext.getContentResolver(), "android_id");
        } else if (str.equalsIgnoreCase("macaddress") && Session.getSession().isWifiStateEnabled() && (wifiManager = (WifiManager) applicationContext.getSystemService(Context.WIFI_SERVICE)) != null) {
            macAddress = wifiManager.getConnectionInfo().getMacAddress();
        }
        String strHashedString = hashedString(macAddress, str2);
        if (Log.isLoggable("SessionM.CPI", 3)) {
            Log.d("SessionM.CPI", String.format("Retreived id with type: %s algorithm: %s id: %s", str, str2, macAddress));
        }
        return strHashedString;
    }

    public static String hashedString(String str, String str2) {
        try {
            if (!str2.equalsIgnoreCase("none")) {
                MessageDigest messageDigest = MessageDigest.getInstance(str2);
                byte[] bArr = new byte[messageDigest.getDigestLength()];
                messageDigest.update(str.getBytes("iso-8859-1"), 0, str.length());
                return convertToHex(messageDigest.digest());
            }
            return str;
        } catch (Exception e) {
            if (Log.isLoggable("SessionM.CPI", 5)) {
                Log.w("SessionM.CPI", "error hashing id " + e);
                return str;
            }
            return str;
        }
    }

    private static String convertToHex(byte[] bArr) {
        StringBuffer stringBuffer = new StringBuffer();
        for (byte b : bArr) {
            int i = (b >>> 4) & 15;
            int i2 = 0;
            while (true) {
                if (i < 0 || i > 9) {
                    stringBuffer.append((char) ((i - 10) + 97));
                } else {
                    stringBuffer.append((char) (i + 48));
                }
                int i3 = b & 15;
                int i4 = i2 + 1;
                if (i2 >= 1) {
                    break;
                }
                i2 = i4;
                i = i3;
            }
        }
        return stringBuffer.toString();
    }
}
