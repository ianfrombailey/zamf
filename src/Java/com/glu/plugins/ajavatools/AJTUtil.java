package com.glu.plugins.ajavatools;

import android.content.Context;
import android.app.AlarmManager;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.content.res.Resources;
import android.net.Uri;
import android.os.Environment;
import java.io.File;
import java.io.FileInputStream;
import java.util.List;
import java.util.Properties;
import javax.crypto.Cipher;
import javax.crypto.CipherInputStream;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.SecretKeySpec;

public class AJTUtil {
    private static final String SHAREDPREF_KEY_DL_REPORTED_PER_VERSION = "dl-reported-";
    private static final String SHAREDPREF_KEY_DL_TYPE_PER_VERSION = "dl-type-";
    private static final String SHAREDPREF_KEY_RESTORED = "restored";
    private static final String SHAREDPREF_KEY_RUNS_PER_VERSION = "runcount-";
    private static final String SHAREDPREF_KEY_RUNS_TOTAL = "runcount";
    private static final String SHAREDPREF_NAME = "ajt";
    private static boolean grc_incremented = false;
    private static boolean grctv_incremented = false;
    private static Properties p;

    public static boolean LaunchGame(String packageName, String altURL) {
        AJavaTools.Log("LaunchGame( " + packageName + ", " + altURL + " )");
        try {
            List<PackageInfo> pl = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getInstalledPackages(1);
            for (PackageInfo p2 : pl) {
                if (p2.packageName.equals(packageName)) {
                    AJavaTools.Log("Game Found - Launching");
                    new Intent("android.intent.action.MAIN");
                    PackageManager pm = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager();
                    Intent i = pm.getLaunchIntentForPackage(packageName);
                    i.addCategory("android.intent.category.LAUNCHER");
                    AJavaTools.getPlatformEnvironment().getCurrentActivity().startActivity(i);
                    return true;
                }
            }
            AJavaTools.Log("Game Not Found");
            if (altURL != null && !altURL.equals("")) {
                AJavaTools.Log("Launching Alt URL");
                AJavaTools.getPlatformEnvironment().getCurrentActivity().startActivity(new Intent("android.intent.action.VIEW", Uri.parse(altURL)));
            }
        } catch (Exception e) {
            if (AJavaTools.DEBUG) {
                e.printStackTrace();
            }
        }
        return false;
    }

    public static void RelaunchGame() {
        AJavaTools.Log("RelaunchGame()");
        AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                PendingIntent pi = PendingIntent.getActivity(AJavaTools.getPlatformEnvironment().getCurrentActivity(), 0, AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getLaunchIntentForPackage(AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName()), 0);
                AlarmManager am = (AlarmManager) AJavaTools.getPlatformEnvironment().getCurrentActivity().getSystemService(Context.ALARM_SERVICE);
                am.set(0, System.currentTimeMillis() + 2000, pi);
                AJavaTools.getPlatformEnvironment().getCurrentActivity().finish();
            }
        });
    }

    public static String GetProperty(String key, String fallback) {
        String callback = GetProperty(key);
        return callback == null ? fallback : callback;
    }

    public static String GetProperty(String key) {
        AJavaTools.Log("GetProperty( " + key + " )");
        if (key != null && key.equals("DEVELOPMENT_BUILD")) {
            AJavaTools.Log("ERROR: Cannot query \"" + key + "\", returning \"false\"");
            return "false";
        }
        if (p == null) {
            AJavaTools.Log("Initializing properties");
            AJavaTools.Log("Checking for: " + AJTGameInfo.GetFilesPath() + "/properties-" + AJTGameInfo.GetVersionCode() + ".dat");
            File dynamicProperties = new File(AJTGameInfo.GetFilesPath() + "/properties-" + AJTGameInfo.GetVersionCode() + ".dat");
            if (dynamicProperties.exists()) {
                AJavaTools.Log("Found properties.dat override");
            }
            p = new Properties();
            try {
                byte[] skey = {-87, -52, 54, -72, 14, -98, 92, 37, -108, 125, -128, -42, 118, -93, -10, 56};
                byte[] iv = {-5, 49, 4, -65, -56, -37, 77, -37, -69, -50, 44, 56, -25, -128, -42, 126};
                Cipher cipher = Cipher.getInstance("AES/CBC/PKCS5Padding");
                cipher.init(2, new SecretKeySpec(skey, "AES"), new IvParameterSpec(iv));
                p.load(new CipherInputStream(dynamicProperties.exists() ? new FileInputStream(dynamicProperties) : AJavaTools.getPlatformEnvironment().getCurrentActivity().getResources().openRawResource(AJavaTools.getPlatformEnvironment().getCurrentActivity().getResources().getIdentifier("raw/properties", null, AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName())), cipher));
            } catch (Exception e) {
                AJavaTools.Log("Failed to load properties");
                if (AJavaTools.DEBUG) {
                    e.printStackTrace();
                }
            }
        }
        return p.getProperty(key);
    }

    public static String GetOBBDownloadPlan() {
        AJavaTools.Log("GetOBBDownloadPlan()");
        String vc = Integer.toString(AJTGameInfo.GetVersionCode());
        SharedPreferences prefs = AJavaTools.getPlatformEnvironment().getCurrentActivity().getSharedPreferences("ajt", 0);
        if (prefs.getBoolean(SHAREDPREF_KEY_DL_REPORTED_PER_VERSION + vc, false)) {
            return "old";
        }
        String dltype = prefs.getString("dl-type-" + vc, "aaa");
        SharedPreferences.Editor edit = prefs.edit();
        edit.putBoolean(SHAREDPREF_KEY_DL_REPORTED_PER_VERSION + vc, true);
        edit.commit();
        return dltype;
    }

    public static boolean IsDataRestored() {
        AJavaTools.Log("IsDataRestored()");
        SharedPreferences prefs = AJavaTools.getPlatformEnvironment().getCurrentActivity().getSharedPreferences("ajt", 0);
        boolean restored = prefs.getBoolean(SHAREDPREF_KEY_RESTORED, false);
        if (restored) {
            SharedPreferences.Editor edit = prefs.edit();
            edit.remove(SHAREDPREF_KEY_RESTORED);
            edit.commit();
        }
        return restored;
    }

    public static int GetRunCount() {
        AJavaTools.Log("GetRunCount()");
        SharedPreferences prefs = AJavaTools.getPlatformEnvironment().getCurrentActivity().getSharedPreferences("ajt", 0);
        int count = prefs.getInt(SHAREDPREF_KEY_RUNS_TOTAL, 0);
        if (!grc_incremented) {
            SharedPreferences.Editor edit = prefs.edit();
            edit.putInt(SHAREDPREF_KEY_RUNS_TOTAL, count + 1);
            edit.commit();
            grc_incremented = true;
        }
        return count;
    }

    public static int GetRunCountThisVersion() {
        AJavaTools.Log("GetRunCountThisVersion()");
        String vc = Integer.toString(AJTGameInfo.GetVersionCode());
        SharedPreferences prefs = AJavaTools.getPlatformEnvironment().getCurrentActivity().getSharedPreferences("ajt", 0);
        int count = prefs.getInt(SHAREDPREF_KEY_RUNS_PER_VERSION + vc, 0);
        if (!grctv_incremented) {
            SharedPreferences.Editor edit = prefs.edit();
            edit.putInt(SHAREDPREF_KEY_RUNS_PER_VERSION + vc, count + 1);
            edit.commit();
            grctv_incremented = true;
        }
        return count;
    }

    public static void SendBroadcast(String action, String uri) {
        AJavaTools.Log("SendBroadcast( " + action + ", " + uri + " )");
        if (uri != null && uri.contains("external")) {
            uri = uri.replaceFirst("external", "file://" + Environment.getExternalStorageDirectory());
            AJavaTools.Log("Expanded uri to: " + uri);
        }
        AJavaTools.getPlatformEnvironment().getCurrentActivity().sendBroadcast(new Intent(action, Uri.parse(uri)));
    }

    public static void VerifySignature() {
        AJavaTools.Log("VerifySignature()");
        boolean valid = false;
        String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
        Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
        try {
            Signature[] sigs = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getPackageInfo(packageName, 64).signatures;
            for (Signature sig : sigs) {
                if (sig.hashCode() == 694135933 || sig.hashCode() == -1781156031) {
                    valid = true;
                }
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
        if (!valid) {
            AJavaTools.Log("VerifySignature() Failed");
            AJTUI.ShowToast(resources.getString(resources.getIdentifier("string/invalid_signature", null, packageName)));
            try {
                Thread.sleep(3000L);
            } catch (Exception e2) {
            }
            AJavaTools.getPlatformEnvironment().getCurrentActivity().finish();
        }
    }
}
