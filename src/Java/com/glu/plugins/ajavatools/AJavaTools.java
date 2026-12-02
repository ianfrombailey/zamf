package com.glu.plugins.ajavatools;

import android.os.Environment;
import android.util.Log;
import java.io.File;

public class AJavaTools {
    private static final String VERSION = "2.7.2";
    private static AJavaToolsCallbacks callbacks;
    private static AJavaToolsPlatformEnvironment platformEnvironment;
    public static boolean DEBUG = false;
    public static boolean TRUE_DEBUG = false;
    private static boolean didInit = false;

    public static void Init(AJavaToolsPlatformEnvironment pe, AJavaToolsCallbacks cb, boolean debug) {
        TRUE_DEBUG = debug;
        DEBUG = debug || new File(new StringBuilder().append(Environment.getExternalStorageDirectory().toString()).append("/.gludebug").toString()).exists();
        platformEnvironment = pe;
        callbacks = cb;
        if (!didInit) {
            Log("AJavaTools Version: 2.7.2");
        }
        Log("Init( " + debug + " )");
        AJTUtil.GetRunCount();
        didInit = true;
    }

    public static void Log(String msg) {
        if (DEBUG) {
            Log.d("AJavaTools", msg);
        }
    }

    public static AJavaToolsPlatformEnvironment getPlatformEnvironment() {
        return platformEnvironment;
    }

    public static AJavaToolsCallbacks getCallbacks() {
        return callbacks;
    }
}
