package com.glu.plugins.ajavatools;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;
import android.util.DisplayMetrics;
import android.view.WindowManager;
import java.io.File;
import java.util.List;
import java.util.Locale;

public class AJTDeviceInfo {
    private static int screenWidth = 0;
    private static int screenHeight = 0;

    public static int GetScreenWidth() {
        AJavaTools.Log("GetScreenWidth()");
        if (screenWidth != 0) {
            return screenWidth;
        }
        CheckScreenDimensions();
        return screenWidth;
    }

    public static int GetScreenHeight() {
        AJavaTools.Log("GetScreenHeight()");
        if (screenHeight != 0) {
            return screenHeight;
        }
        CheckScreenDimensions();
        return screenHeight;
    }

    public static int GetScreenLayout() {
        AJavaTools.Log("GetScreenLayout()");
        return AJavaTools.getPlatformEnvironment().getCurrentActivity().getResources().getConfiguration().screenLayout & 15;
    }

    public static double GetScreenDiagonalInches() {
        AJavaTools.Log("GetScreenDiagonalInches()");
        DisplayMetrics dm = AJavaTools.getPlatformEnvironment().getCurrentActivity().getResources().getDisplayMetrics();
        float screenWidth2 = dm.widthPixels / dm.xdpi;
        float screenHeight2 = dm.heightPixels / dm.ydpi;
        return Math.sqrt(Math.pow(screenWidth2, 2.0d) + Math.pow(screenHeight2, 2.0d));
    }

    public static String GetDeviceLanguage() {
        AJavaTools.Log("GetDeviceLanguage()");
        return Locale.getDefault().getLanguage();
    }

    public static String GetiOSCompatibleDeviceLanguage() {
        AJavaTools.Log("GetDeviceLanguage()");
        String androidLocale = Locale.getDefault().getLanguage();
        if (androidLocale.equals("zh")) {
            if (Locale.getDefault().equals(Locale.CHINA)) {
                return "zh-Hans";
            }
            return "zh-Hant";
        }
        return androidLocale;
    }

    public static String GetDeviceCountry() {
        AJavaTools.Log("GetDeviceCountry()");
        return Locale.getDefault().getCountry();
    }

    public static void SetDeviceLocale(String language, String country) {
        Locale locale;
        AJavaTools.Log("SetDeviceLocale( " + language + ", " + country + " )");
        if (country != null && !country.equals("")) {
            locale = new Locale(language, country);
        } else {
            locale = new Locale(language);
        }
        Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
        Locale.setDefault(locale);
        Configuration config = new Configuration();
        config.locale = locale;
        resources.updateConfiguration(config, resources.getDisplayMetrics());
    }

    public static int GetDeviceSDKVersion() {
        AJavaTools.Log("GetDeviceSDKVersion()");
        return Build.VERSION.SDK_INT;
    }

    public static boolean IsExternalStorageMounted() {
        AJavaTools.Log("IsExternalStorageMounted()");
        return Environment.getExternalStorageState().equals("mounted");
    }

    public static boolean IsDeviceRooted() {
        AJavaTools.Log("IsDeviceRooted()");
        try {
            List<PackageInfo> pl = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getInstalledPackages(1);
            for (PackageInfo p : pl) {
                if (p.packageName.equals("com.noshufou.android.su") || p.packageName.equals("com.noshufou.android.su.elite") || p.packageName.equals("com.cih.game_cih") || p.packageName.equals("com.cih.gamecih") || p.packageName.equals("com.keramidas.TitaniumBackup") || p.packageName.equals("com.keramidas.TitaniumBackupPro") || p.packageName.equals("com.speedsoftware.rootexplorer") || p.packageName.equals("com.koushikdutta.rommanager") || p.packageName.equals("com.koushikdutta.rommanager.license") || p.packageName.equals("eu.chainfire.supersu")) {
                    return true;
                }
            }
        } catch (Exception e) {
        }
        return false;
    }

    public static String GetAndroidID() {
        AJavaTools.Log("GetAndroidID()");
        return Settings.Secure.getString(AJavaTools.getPlatformEnvironment().getCurrentActivity().getContentResolver(), "android_id");
    }

    public static String GetExternalStorageDirectory() {
        AJavaTools.Log("GetExternalStorageDirectory()");
        return Environment.getExternalStorageDirectory().getPath();
    }

    private static void CheckScreenDimensions() {
        try {
            AJavaTools.Log("Checking getCurrentFocus()");
            screenHeight = AJavaTools.getPlatformEnvironment().getCurrentActivity().getWindow().getCurrentFocus().getHeight();
            screenWidth = AJavaTools.getPlatformEnvironment().getCurrentActivity().getWindow().getCurrentFocus().getWidth();
        } catch (Exception e) {
            AJavaTools.Log("geCurrentFocus() Failed");
            try {
                AJavaTools.Log("Checking getDecorView()");
                screenHeight = AJavaTools.getPlatformEnvironment().getCurrentActivity().getWindow().getDecorView().getHeight();
                screenWidth = AJavaTools.getPlatformEnvironment().getCurrentActivity().getWindow().getDecorView().getWidth();
            } catch (Exception e2) {
                AJavaTools.Log("getDecorView() Failed");
                try {
                    AJavaTools.Log("Checking getWindowManager().getDefaultDisplay()");
                    screenHeight = AJavaTools.getPlatformEnvironment().getCurrentActivity().getWindow().getWindowManager().getDefaultDisplay().getHeight();
                    screenWidth = AJavaTools.getPlatformEnvironment().getCurrentActivity().getWindow().getWindowManager().getDefaultDisplay().getWidth();
                } catch (Exception e3) {
                    AJavaTools.Log("getWindowManager().getDefaultDisplay() Failed");
                    try {
                        AJavaTools.Log("Checking getSystemService(WINDOW_SERVICE).getDefaultDisplay()");
                        screenHeight = ((WindowManager) AJavaTools.getPlatformEnvironment().getCurrentActivity().getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay().getHeight();
                        screenWidth = ((WindowManager) AJavaTools.getPlatformEnvironment().getCurrentActivity().getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay().getWidth();
                    } catch (Exception e4) {
                        AJavaTools.Log("getSystemService(WINDOW_SERVICE).getDefaultDisplay() Failed");
                        AJavaTools.Log("ERROR: Could not determine screen height");
                    }
                }
            }
        }
    }

    public static boolean IsGluDebug() {
        AJavaTools.Log("IsGluDebug()");
        return new File(Environment.getExternalStorageDirectory().toString() + "/.gludebug").exists();
    }
}
