package com.glu.plugins.ajavatools;

import android.os.Environment;

public class AJTGameInfo {
    public static String GetPackageName() {
        AJavaTools.Log("GetPackageName()");
        return AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
    }

    public static String GetVersionName() {
        AJavaTools.Log("GetVersionName()");
        try {
            return AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getPackageInfo(AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName(), 0).versionName;
        } catch (Exception e) {
            return "";
        }
    }

    public static int GetVersionCode() {
        AJavaTools.Log("GetVersionCode()");
        try {
            return AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getPackageInfo(AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName(), 0).versionCode;
        } catch (Exception e) {
            return 0;
        }
    }

    public static String GetFilesPath() {
        AJavaTools.Log("GetFilesPath()");
        return AJavaTools.getPlatformEnvironment().getCurrentActivity().getFilesDir().getPath();
    }

    public static String GetExternalFilesPath() {
        AJavaTools.Log("GetExternalFilesPath()");
        return Environment.getExternalStorageDirectory().getPath() + "/Android/data/" + GetPackageName() + "/files";
    }
}
