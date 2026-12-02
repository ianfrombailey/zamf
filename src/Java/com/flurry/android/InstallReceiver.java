package com.flurry.android;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.os.Handler;
import android.os.HandlerThread;
import android.util.Log;
import java.io.File;
import java.io.FileInputStream;
import java.net.URLDecoder;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public final class InstallReceiver extends BroadcastReceiver {
    private final Handler aG;
    private File eq = null;

    static File a(InstallReceiver installReceiver) {
        return installReceiver.eq;
    }

    static String c(File file) {
        return a(file);
    }

    public InstallReceiver() {
        HandlerThread handlerThread = new HandlerThread("InstallReceiver");
        handlerThread.start();
        this.aG = new Handler(handlerThread.getLooper());
    }

    @Override
    public final void onReceive(Context context, Intent intent) {
        com.flurry.android.db.e("InstallReceiver", "Received an Install nofication of " + intent.getAction());
        this.eq = context.getFileStreamPath(".flurryinstallreceiver.");
        com.flurry.android.db.e("InstallReceiver", "fInstallReceiverFile is " + this.eq);
        if (FlurryAgent.isCaptureUncaughtExceptions()) {
            Thread.setDefaultUncaughtExceptionHandler(new FlurryAgent.FlurryDefaultExceptionHandler());
        }
        String string = intent.getExtras().getString("referrer");
        com.flurry.android.db.e("InstallReceiver", "Received an Install referrer of " + string);
        if (string == null || !"com.android.vending.INSTALL_REFERRER".equals(intent.getAction())) {
            com.flurry.android.db.e("InstallReceiver", "referrer is null");
            return;
        }
        if (!string.contains("=")) {
            com.flurry.android.db.e("InstallReceiver", "referrer is before decoding: " + string);
            string = URLDecoder.decode(string);
            com.flurry.android.db.e("InstallReceiver", "referrer is: " + string);
        }
        x(string);
    }

    private static String a(File file) {
        FileInputStream fileInputStream = null;
        StringBuffer stringBuffer = null;
        try {
            fileInputStream = new FileInputStream(file);
            stringBuffer = new StringBuffer();
            byte[] bArr = new byte[1024];
            while (true) {
                int i = fileInputStream.read(bArr);
                if (i <= 0) {
                    break;
                }
                stringBuffer.append(new String(bArr, 0, i));
            }
        } catch (Throwable th) {
            com.flurry.android.db.b("InstallReceiver", "Error when loading persistent file", th);
        } finally {
            bd.a(fileInputStream);
        }
        if (stringBuffer != null) {
            return stringBuffer.toString();
        }
        return null;
    }

    static Map<String, List<String>> e(String str) {
        HashMap map = new HashMap();
        String[] strArrSplit = str.split("&");
        int length = strArrSplit.length;
        for (int i = 0; i < length; i++) {
            String[] strArrSplit2 = strArrSplit[i].split("=");
            if (strArrSplit2.length != 2) {
                com.flurry.android.db.c("InstallReceiver", "Invalid referrer Element: " + strArrSplit[i] + " in referrer tag " + str);
            } else {
                String strDecode = URLDecoder.decode(strArrSplit2[0]);
                String strDecode2 = URLDecoder.decode(strArrSplit2[1]);
                if (map.get(strDecode) == null) {
                    map.put(strDecode, new ArrayList());
                }
                ((List) map.get(strDecode)).add(strDecode2);
            }
        }
        StringBuilder sb = new StringBuilder();
        if (map.get("utm_source") == null) {
            sb.append("Campaign Source is missing.\n");
        }
        if (map.get("utm_medium") == null) {
            sb.append("Campaign Medium is missing.\n");
        }
        if (map.get("utm_campaign") == null) {
            sb.append("Campaign Name is missing.\n");
        }
        if (sb.length() > 0) {
            Log.w("Detected missing referrer keys", sb.toString());
        }
        return map;
    }

    private synchronized void x(String str) {
        this.aG.post(new cj(this, str));
    }
}
