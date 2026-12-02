package com.tapjoy;

import android.util.Log;
import java.util.ArrayList;

public class TapjoyLog {
    private static final int MAX_STRING_SIZE = 4096;
    private static final String TAG = "TapjoyLog";
    private static ArrayList<String> logHistory;
    private static boolean showLog = false;
    private static boolean saveLog = false;

    public static void enableLogging(boolean enable) {
        Log.i(TAG, "enableLogging: " + enable);
        showLog = enable;
    }

    public static void saveLogHistory(boolean save) {
        saveLog = save;
        if (saveLog) {
            logHistory = new ArrayList<>(1024);
        } else {
            logHistory = null;
        }
    }

    public static void clearLogHistory() {
        if (logHistory != null) {
            logHistory.clear();
        }
    }

    public static ArrayList<String> getLogHistory() {
        return logHistory;
    }

    public static void i(String tag, String msg) {
        if (showLog) {
            if (msg.length() > 4096) {
                for (int i = 0; i <= msg.length() / 4096; i++) {
                    int start = i * 4096;
                    int end = (i + 1) * 4096;
                    if (end > msg.length()) {
                        end = msg.length();
                    }
                    Log.i(tag, msg.substring(start, end));
                }
            } else {
                Log.i(tag, msg);
            }
        }
        if (saveLog) {
            logHistory.add(msg);
        }
    }

    public static void e(String tag, String msg) {
        if (showLog) {
            Log.e(tag, msg);
        }
        if (saveLog) {
            logHistory.add(msg);
        }
    }

    public static void w(String tag, String msg) {
        if (showLog) {
            Log.w(tag, msg);
        }
        if (saveLog) {
            logHistory.add(msg);
        }
    }

    public static void d(String tag, String msg) {
        if (showLog) {
            Log.d(tag, msg);
        }
        if (saveLog) {
            logHistory.add(msg);
        }
    }

    public static void v(String tag, String msg) {
        if (showLog) {
            Log.v(tag, msg);
        }
        if (saveLog) {
            logHistory.add(msg);
        }
    }
}
