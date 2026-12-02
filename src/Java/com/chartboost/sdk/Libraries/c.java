package com.chartboost.sdk.Libraries;

import android.content.Context;
import android.net.wifi.WifiManager;
import android.provider.Settings;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.impl.al;
import com.chartboost.sdk.impl.am;

public class c {
    private static String b() {
        if (d.c()) {
            return null;
        }
        return b.b(b.a(e()));
    }

    public static String a() {
        return b.b(c());
    }

    private static byte[] c() {
        String strD = d();
        String strB = b();
        am amVar = new am();
        amVar.a("uuid", strD);
        amVar.a("macid", strB);
        return new al().a(amVar);
    }

    private static String d() {
        if (d.c()) {
            return null;
        }
        return Settings.Secure.getString(Chartboost.sharedChartboost().getContext().getContentResolver(), "android_id");
    }

    private static byte[] e() {
        try {
            String macAddress = ((WifiManager) Chartboost.sharedChartboost().getContext().getSystemService(Context.WIFI_SERVICE)).getConnectionInfo().getMacAddress();
            if (macAddress == null || macAddress.equals("")) {
                return null;
            }
            String[] strArrSplit = macAddress.split(":");
            byte[] bArr = new byte[6];
            for (int i = 0; i < strArrSplit.length; i++) {
                bArr[i] = Integer.valueOf(Integer.parseInt(strArrSplit[i], 16)).byteValue();
            }
            return bArr;
        } catch (Exception e) {
            return null;
        }
    }
}
