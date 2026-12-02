package com.glu.plugins.astats;

import android.os.Environment;
import android.util.Log;
import java.io.File;

public class AStats {
    public static boolean DEBUG = false;
    private static final String VERSION = "2.4.2";
    private static AStatsPlatformEnviornment platformEnvironment;

    public static void Init(AStatsPlatformEnviornment pe, boolean debug) {
        DEBUG = debug || new File(new StringBuilder().append(Environment.getExternalStorageDirectory().toString()).append("/.gludebug").toString()).exists();
        platformEnvironment = pe;
        Log("AStats Version: 2.4.2");
    }

    public static AStatsPlatformEnviornment getPlatformEnvironment() {
        return platformEnvironment;
    }

    public static void Log(String msg) {
        if (DEBUG) {
            Log.d("AStats", msg);
        }
    }

    public static void LogError(String msg) {
        if (DEBUG) {
            Log.e("AStats", msg);
        }
    }
}
