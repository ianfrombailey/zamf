package com.glu.plugins.aads;

import android.content.Context;
import android.graphics.Point;
import android.os.Environment;
import android.util.Log;
import android.view.Display;
import android.view.WindowManager;
import java.io.File;

// shared state of the ad plugins: debug logging and the screen size, found by whichever api the device has.
public class AAds {
    public static final String SHAREDPREF_NAME = "aads";
    private static final String VERSION = "2.10.1 +";
    private static AAdsPlatformEnvironment platformEnviornment;
    public static boolean DEBUG = false;
    public static boolean TRUE_DEBUG = false;
    private static boolean didInit = false;
    private static int screenWidth = 0;
    private static int screenHeight = 0;

    public static void Init(boolean debug) {
        LogError("Create a platform enviornment and call the \"other\" Init method");
    }

    public static void Init(boolean debug, AAdsPlatformEnvironment pe) {
        TRUE_DEBUG = debug;
        DEBUG = debug || new File(Environment.getExternalStorageDirectory().toString() + "/.gludebug").exists();
        Log("Init( " + debug + " )");
        if (pe == null) {
            LogError("PlatformEnvironment is null.");
            return;
        }
        platformEnviornment = pe;
        if (!didInit) {
            Log("AAds Version: " + VERSION);
        }
        didInit = true;
    }

    public static void Log(String msg) {
        if (DEBUG) {
            Log.d("AAds", msg);
        }
    }

    public static void LogError(String msg) {
        if (DEBUG) {
            Log.e("AAds", msg);
        }
    }

    public static int GetScreenWidth() {
        if (screenWidth != 0) {
            return screenWidth;
        }
        CheckScreenDimensions();
        return screenWidth;
    }

    public static int GetScreenHeight() {
        if (screenHeight != 0) {
            return screenHeight;
        }
        CheckScreenDimensions();
        return screenHeight;
    }

    // display.getSize() (api 13), then whatever older call works.
    private static void CheckScreenDimensions() {
        try {
            Log("Checking display.getSize()");
            Display display = platformEnviornment.getCurrentActivity().getWindowManager().getDefaultDisplay();
            Point size = new Point();
            display.getSize(size);
            screenWidth = size.x;
            screenHeight = size.y;
            return;
        } catch (NoSuchMethodError e) {
            Log("display.getSize() Failed due to older device");
        } catch (Exception e) {
            Log("display.getSize() Failed");
        }
        try {
            Log("Checking getCurrentFocus()");
            screenHeight = platformEnviornment.getCurrentActivity().getWindow().getCurrentFocus().getHeight();
            screenWidth = platformEnviornment.getCurrentActivity().getWindow().getCurrentFocus().getWidth();
        } catch (Exception e2) {
            Log("getCurrentFocus() Failed");
            try {
                Log("Checking getDecorView()");
                screenHeight = platformEnviornment.getCurrentActivity().getWindow().getDecorView().getHeight();
                screenWidth = platformEnviornment.getCurrentActivity().getWindow().getDecorView().getWidth();
            } catch (Exception e3) {
                Log("getDecorView() Failed");
                try {
                    Log("Checking getWindowManager().getDefaultDisplay()");
                    screenHeight = platformEnviornment.getCurrentActivity().getWindow().getWindowManager().getDefaultDisplay().getHeight();
                    screenWidth = platformEnviornment.getCurrentActivity().getWindow().getWindowManager().getDefaultDisplay().getWidth();
                } catch (Exception e4) {
                    Log("getWindowManager().getDefaultDisplay() Failed");
                    try {
                        Log("Checking getSystemService(WINDOW_SERVICE).getDefaultDisplay()");
                        screenHeight = ((WindowManager) platformEnviornment.getCurrentActivity().getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay().getHeight();
                        screenWidth = ((WindowManager) platformEnviornment.getCurrentActivity().getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay().getWidth();
                    } catch (Exception e5) {
                        Log("getSystemService(WINDOW_SERVICE).getDefaultDisplay() Failed");
                        Log("ERROR: Could not determine screen height");
                    }
                }
            }
        }
    }
}
