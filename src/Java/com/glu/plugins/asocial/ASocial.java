package com.glu.plugins.asocial;

import android.content.Intent;
import android.os.Environment;
import android.util.Log;
import java.io.File;

public class ASocial {
    public static boolean DEBUG = false;
    public static final int FACEBOOK_AUTHORIZE_ACTIVITY_RESULT_CODE = 32665;
    public static final int RC_CHOOSE_MATCH = 10001;
    public static final int RC_RESOLVE = 9001;
    public static final int RC_SELECT_PLAYERS = 10000;
    public static final int RC_UNUSED = 9002;
    public static final String SHAREDPREF_NAME = "asocial";
    private static final String VERSION = "2.5.6";

    public static void Init(boolean debug) {
        DEBUG = debug || new File(new StringBuilder().append(Environment.getExternalStorageDirectory().toString()).append("/.gludebug").toString()).exists();
        Log("ASocial Version: 2.5.6");
    }

    public static void Log(String msg) {
        if (DEBUG) {
            Log.d("ASocial", msg);
        }
    }

    public static void LogError(String msg) {
        if (DEBUG) {
            Log.e("ASocial", msg);
        }
    }

    public static void onStart() {
        Log("ASocial.onStart()");
    }

    public static void onStop() {
        Log("ASocial.onStop()");
        PlayGameServicesGlu.onStop();
    }

    public static void onResume() {
        Log("ASocial.onResume()");
        PlayGameServicesGlu.onResume();
    }

    public static void onActivityResult(int requestCode, int resultCode, Intent data) {
        Log("onActivityResult( " + requestCode + ", " + resultCode + ", " + (data == null ? "null" : data.getAction()) + " )");
        switch (requestCode) {
            case RC_RESOLVE /* 9001 */:
            case RC_UNUSED /* 9002 */:
            case RC_SELECT_PLAYERS /* 10000 */:
            case 10001:
                PlayGameServicesGlu.onActivityResult(requestCode, resultCode, data);
                break;
        }
    }
}
