package com.glu.plugins.anotificationsmanager;

import android.content.Context;
import android.app.AlarmManager;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Environment;
import android.provider.Settings;
import android.util.Log;
import java.io.File;

public class ANotificationManager {
    public static final long DEBUG_GWALLET_CHECK_FREQUENCY = 60000;
    public static final long DEBUG_GWALLET_FRQ_CHECK_FREQUENCY = 60000;
    public static final long DEBUG_S3_CHECK_FREQUENCY = 60000;
    public static final long GWALLET_CHECK_FREQUENCY = 86400000;
    public static final long GWALLET_FRQ_CHECK_FREQUENCY = 3600000;
    public static final int INDEX_GWALLET = 2;
    public static final int INDEX_GWALLET_FRQ = 3;
    public static final int INDEX_LEGACY = 0;
    public static final int INDEX_S3 = 1;
    public static final long S3_CHECK_FREQUENCY = 3600000;
    public static final String SHAREDPREF_KEY_BUILD_TYPE = "BUILD_TYPE";
    public static final String SHAREDPREF_KEY_DEBUG = "DEBUG";
    public static final String SHAREDPREF_KEY_ENABLED = "ENABLED";
    public static final String SHAREDPREF_KEY_GW_FREQUENCY = "GW_FREQUENCY";
    public static final String SHAREDPREF_KEY_GW_LAST_UPDATE = "GW_LAST_UPDATE";
    public static final String SHAREDPREF_KEY_GW_SKU = "GW_SKU";
    public static final String SHAREDPREF_KEY_GW_STORE = "GW_STORE";
    public static final String SHAREDPREF_KEY_GW_URL = "GW_URL";
    public static final String SHAREDPREF_KEY_LAST_UPDATE = "LAST_UPDATE";
    public static final String SHAREDPREF_KEY_LOG = "LOG";
    public static final String SHAREDPREF_KEY_SERVERURL = "SERVERURL";
    public static final String SHAREDPREF_NAME = "anm";
    private static final String VERSION = "2.2.3";
    private static ANotificationsManagerPlatformEnvironment platformEnvironment;
    private static SharedPreferences sprefs;
    private static boolean DEBUG = false;
    private static boolean TRUE_DEBUG = false;

    public static void Init(ANotificationsManagerPlatformEnvironment pe, boolean debug, String buildType, String gwStore, String gwSKU, String gwURL, String legacyServerURL) {
        TRUE_DEBUG = debug;
        DEBUG = TRUE_DEBUG || new File(new StringBuilder().append(Environment.getExternalStorageDirectory().toString()).append("/.gludebug").toString()).exists();
        platformEnvironment = pe;
        if (sprefs == null) {
            sprefs = platformEnvironment.getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
        }
        Log("Init( " + debug + ", " + buildType + ", " + gwStore + ", " + gwSKU + ", " + gwURL + ", " + legacyServerURL + " )");
        Log("ANotificationManager Version: 2.2.3");
        Log("ANDROID_ID: " + Settings.Secure.getString(platformEnvironment.getCurrentActivity().getContentResolver(), "android_id"));
        SharedPreferences.Editor edit = sprefs.edit();
        if (TRUE_DEBUG) {
            edit.putBoolean(SHAREDPREF_KEY_DEBUG, TRUE_DEBUG);
        } else {
            edit.remove(SHAREDPREF_KEY_DEBUG);
        }
        edit.putString(SHAREDPREF_KEY_BUILD_TYPE, buildType);
        edit.putString(SHAREDPREF_KEY_GW_STORE, gwStore);
        edit.putString(SHAREDPREF_KEY_GW_SKU, gwSKU);
        edit.putString(SHAREDPREF_KEY_GW_URL, gwURL);
        if (legacyServerURL != null && !legacyServerURL.equals("")) {
            try {
                if (platformEnvironment.getCurrentActivity().getPackageManager().getPackageInfo(platformEnvironment.getCurrentActivity().getPackageName(), 0).versionName.equals("1.0.0") || platformEnvironment.getCurrentActivity().getPackageManager().getPackageInfo(platformEnvironment.getCurrentActivity().getPackageName(), 0).versionCode <= 100) {
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("**********                WARNING                **********");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("Attempted to use URL override on initial release, ignoring.");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                } else {
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("**********                WARNING                **********");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("Using legacy URL override.");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    LogError("***********************************************************");
                    edit.putString(SHAREDPREF_KEY_SERVERURL, legacyServerURL);
                }
            } catch (Exception e) {
                if (DEBUG) {
                    e.printStackTrace();
                }
                edit.putString(SHAREDPREF_KEY_SERVERURL, legacyServerURL);
            }
        } else {
            edit.remove(SHAREDPREF_KEY_SERVERURL);
        }
        edit.commit();
        ClearActiveNotifications();
        if (sprefs.getBoolean(SHAREDPREF_KEY_ENABLED, true)) {
            ScheduleServerChecks();
        }
    }

    public static void ScheduleNotificationSecFromNow(int time, String message, String uri) {
        Log("ScheduleNotificationSecFromNow( " + time + ", " + message + ", " + uri + " )");
        ScheduleNotificationMillisFromEpoch(System.currentTimeMillis() + ((long) (time * 1000)), message, uri);
    }

    public static void ScheduleNotificationMillisFromEpoch(long time, String message, String uri) {
        Log("ScheduleNotificationMillisFromEpoch( " + time + ", " + message + ", " + uri + " )");
        if (IsEnabled()) {
            Intent i = new Intent(platformEnvironment.getCurrentActivity(), NotificationReceiver.class);
            i.putExtra("time", time);
            i.putExtra("message", message);
            i.putExtra("url", uri);
            i.putExtra("source", "game");
            PendingIntent pi = PendingIntent.getBroadcast(platformEnvironment.getCurrentActivity(), (int) time, i, PendingIntent.FLAG_UPDATE_CURRENT);
            AlarmManager am = (AlarmManager) platformEnvironment.getCurrentActivity().getSystemService(Context.ALARM_SERVICE);
            am.set(0, time, pi);
            if (sprefs == null) {
                sprefs = platformEnvironment.getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
            }
            String log = sprefs.getString(SHAREDPREF_KEY_LOG, "");
            SharedPreferences.Editor edit = sprefs.edit();
            edit.putString(SHAREDPREF_KEY_LOG, log + time + "|" + message + "|" + uri + "|game;");
            edit.commit();
        }
    }

    public static void ClearActiveNotifications() {
        Log("ClearActiveNotifications()");
        try {
            ((NotificationManager) platformEnvironment.getCurrentActivity().getSystemService(Context.NOTIFICATION_SERVICE)).cancelAll();
        } catch (Exception e) {
        }
    }

    public static void ClearScheduledNotifications() {
        Log("ClearScheduledNotifications()");
        try {
            if (sprefs == null) {
                sprefs = platformEnvironment.getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
            }
            Intent in = new Intent(platformEnvironment.getCurrentActivity(), NotificationReceiver.class);
            AlarmManager am = (AlarmManager) platformEnvironment.getCurrentActivity().getSystemService(Context.ALARM_SERVICE);
            String log = sprefs.getString(SHAREDPREF_KEY_LOG, null);
            if (log != null) {
                String newLog = "";
                String[] aLog = log.split(";");
                for (int i = 0; i < aLog.length; i++) {
                    int firstPipe = aLog[i].indexOf("|");
                    long time = Long.parseLong(aLog[i].substring(0, firstPipe));
                    if (!sprefs.getBoolean(SHAREDPREF_KEY_ENABLED, true) || aLog[i].endsWith("game")) {
                        PendingIntent pi = PendingIntent.getBroadcast(platformEnvironment.getCurrentActivity(), (int) time, in, PendingIntent.FLAG_UPDATE_CURRENT);
                        am.cancel(pi);
                    } else {
                        newLog = newLog + aLog[i] + ";";
                    }
                }
                SharedPreferences.Editor edit = sprefs.edit();
                if (newLog.equals("")) {
                    edit.remove(SHAREDPREF_KEY_LOG);
                } else {
                    edit.putString(SHAREDPREF_KEY_LOG, newLog);
                }
                edit.commit();
            }
        } catch (Exception e) {
        }
    }

    public static boolean IsEnabled() {
        Log("IsEnabled()");
        if (sprefs == null) {
            sprefs = platformEnvironment.getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
        }
        return sprefs.getBoolean(SHAREDPREF_KEY_ENABLED, true);
    }

    public static void SetEnabled(boolean enable) {
        Log("SetEnabled(" + enable + ")");
        if (sprefs == null) {
            sprefs = platformEnvironment.getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
        }
        boolean toggle = sprefs.getBoolean(SHAREDPREF_KEY_ENABLED, true) ^ enable;
        SharedPreferences.Editor edit = sprefs.edit();
        edit.putBoolean(SHAREDPREF_KEY_ENABLED, enable);
        edit.commit();
        if (toggle) {
            if (enable) {
                ScheduleServerChecks();
            } else {
                CancelServerChecks();
                ClearScheduledNotifications();
            }
        }
    }

    private static void ScheduleServerChecks() {
        Log("ScheduleServerChecks()");
        AlarmManager am = (AlarmManager) platformEnvironment.getCurrentActivity().getSystemService(Context.ALARM_SERVICE);
        Intent i = new Intent(platformEnvironment.getCurrentActivity(), NotificationReceiver.class);
        i.putExtra("message", "s3check");
        PendingIntent pi = PendingIntent.getBroadcast(platformEnvironment.getCurrentActivity(), 1, i, PendingIntent.FLAG_UPDATE_CURRENT);
        am.setInexactRepeating(0, System.currentTimeMillis() + 1000, DEBUG ? 60000L : 3600000L, pi);
    }

    private static void CancelServerChecks() {
        Log("CancelServerChecks()");
        AlarmManager am = (AlarmManager) platformEnvironment.getCurrentActivity().getSystemService(Context.ALARM_SERVICE);
        Intent i = new Intent(platformEnvironment.getCurrentActivity(), NotificationReceiver.class);
        PendingIntent pi = PendingIntent.getBroadcast(platformEnvironment.getCurrentActivity(), 0, i, PendingIntent.FLAG_UPDATE_CURRENT);
        am.cancel(pi);
        PendingIntent pi2 = PendingIntent.getBroadcast(platformEnvironment.getCurrentActivity(), 1, i, PendingIntent.FLAG_UPDATE_CURRENT);
        am.cancel(pi2);
    }

    private static void Log(String msg) {
        if (DEBUG) {
            Log.d("ANotificationManager", msg);
        }
    }

    private static void LogError(String msg) {
        if (DEBUG) {
            Log.e("ANotificationManager", msg);
        }
    }
}
