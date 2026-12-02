package com.glu.plugins.astats;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Build;
import android.provider.Settings;
import android.telephony.TelephonyManager;
import com.flurry.android.FlurryAgent;
import java.lang.reflect.Field;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

public class FlurryGlu {
    private static final String SHAREDPREF_KEY_ACTIVEKEY = "ACTIVE_KEY";
    private static final String SHAREDPREF_KEY_RUNS = "RUNS";
    private static final String SHAREDPREF_KEY_USER = "USER_ID";
    private static final String SHAREDPREF_NAME = "aflurry";
    private static boolean appStarted = false;
    private static boolean didInit = false;
    private static Map<String, String> extras;
    private static long startTime;

    public static void SetExtras(boolean junk, String[] params) {
        AStats.Log("Flurry.SetExtras( params[] )");
        if (AStats.DEBUG && params != null && params.length % 2 != 0) {
            AStats.LogError("Error - params has an odd length when it should be even (key/value pairs), last key will be ignored.");
        }
        if (extras == null) {
            InitializeExtras();
        }
        if (params != null) {
            for (int i = 0; i < params.length - 1; i += 2) {
                AStats.Log("params " + params[i] + ": " + params[i + 1]);
                extras.put(params[i], params[i + 1]);
            }
        }
    }

    public static void StartSession(String key) {
        AStats.Log("Flurry.StartSession( " + key + " )");
        if (key == null || key.equals("")) {
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("**********                WARNING                **********");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("Flurry is disabled, because no keys were passed in.");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            return;
        }
        startTime = System.currentTimeMillis();
        FlurryAgent.setLogEnabled(AStats.DEBUG);
        FlurryAgent.onStartSession(AStats.getPlatformEnvironment().getCurrentActivity(), key);
        didInit = true;
        boolean badLaunch = AStats.getPlatformEnvironment().getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0).contains(SHAREDPREF_KEY_ACTIVEKEY);
        if (AStats.DEBUG && badLaunch) {
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("**********                WARNING                **********");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("StartSession called twice with no EndSession. Make sure to");
            AStats.LogError("end all sessions.");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
        }
        SharedPreferences prefs = AStats.getPlatformEnvironment().getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
        SharedPreferences.Editor edit = prefs.edit();
        edit.putBoolean(SHAREDPREF_KEY_ACTIVEKEY, true);
        edit.commit();
        String userID = prefs.getString("USER_ID", null);
        if (userID == null) {
            if (userID == null) {
                try {
                    TelephonyManager tm = (TelephonyManager) AStats.getPlatformEnvironment().getCurrentActivity().getSystemService(Context.TELEPHONY_SERVICE);
                    if (tm != null) {
                        userID = tm.getDeviceId();
                    }
                } catch (Exception e) {
                }
                if (userID != null) {
                    AStats.Log("Got Telephony User ID: " + userID);
                }
            }
            if (userID == null) {
                try {
                    Class<?> cls = Class.forName("android.os.Build");
                    Field f = cls.getDeclaredField("SERIAL");
                    userID = (String) f.get(cls);
                } catch (Exception e2) {
                }
                if (userID != null) {
                    AStats.Log("Got Serial User ID: " + userID);
                }
            }
            if (userID == null) {
                try {
                    userID = Settings.Secure.getString(AStats.getPlatformEnvironment().getCurrentActivity().getContentResolver(), "android_id");
                } catch (Exception e3) {
                }
                if (userID != null) {
                    AStats.Log("Got Android ID: " + userID);
                }
            }
            if (userID == null) {
                userID = "UNKNOWN";
                AStats.Log("Could not determine userID");
            } else {
                edit.putString("USER_ID", userID);
                edit.commit();
            }
        }
        FlurryAgent.setUserId(userID);
        if (!appStarted) {
            int runCount = prefs.getInt(SHAREDPREF_KEY_RUNS, 0);
            if (runCount == 0) {
                LogEvent("NewUser");
            }
            String[] rc = {"count", Integer.toString(runCount)};
            edit.putInt(SHAREDPREF_KEY_RUNS, runCount + 1);
            edit.commit();
            LogEvent("AppStart", rc);
            appStarted = true;
        }
        LogEvent("SessionStart");
        String[] crash = new String[2];
        crash[0] = "info";
        crash[1] = badLaunch ? "crash" : "normal";
        LogEvent("ExitType", crash);
        appStarted = true;
    }

    public static void LogEvent(String eventId) {
        AStats.Log("Flurry.LogEvent( " + eventId + " )");
        LogEvent(eventId, (Map<String, String>) null, false);
    }

    public static void LogEvent(String eventId, boolean timed) {
        AStats.Log("Flurry.LogEvent( " + eventId + ", " + timed + " )");
        LogEvent(eventId, (Map<String, String>) null, timed);
    }

    public static void LogEvent(String eventId, String[] params) {
        AStats.Log("Flurry.LogEvent( " + eventId + ", params[] )");
        LogEvent(eventId, params, false);
    }

    public static void LogEvent(String eventId, String[] params, boolean timed) {
        AStats.Log("Flurry.LogEvent( " + eventId + ", params[], " + timed + " )");
        if (AStats.DEBUG && params != null && params.length % 2 != 0) {
            AStats.LogError("Error - params has an odd length when it should be even (key/value pairs), last key will be ignored.");
        }
        Map<String, String> m = new HashMap<>();
        if (params != null) {
            for (int i = 0; i < params.length - 1; i += 2) {
                m.put(params[i], params[i + 1]);
            }
        }
        LogEvent(eventId, m, timed);
    }

    public static void LogEvent(String eventId, Map<String, String> dict, boolean timed) {
        AStats.Log("Flurry.LogEvent( " + eventId + ", map, " + timed + " )");
        if (didInit) {
            if (AStats.DEBUG && !AStats.getPlatformEnvironment().getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0).contains(SHAREDPREF_KEY_ACTIVEKEY)) {
                AStats.LogError("***********************************************************");
                AStats.LogError("***********************************************************");
                AStats.LogError("***********************************************************");
                AStats.LogError("**********                WARNING                **********");
                AStats.LogError("***********************************************************");
                AStats.LogError("***********************************************************");
                AStats.LogError("***********************************************************");
                AStats.LogError("LogEvent called while a session is not running. This event");
                AStats.LogError("will be lost.");
                AStats.LogError("***********************************************************");
                AStats.LogError("***********************************************************");
                AStats.LogError("***********************************************************");
            }
            if (AStats.DEBUG && dict != null && dict.size() > 0) {
                AStats.Log("Parameters:");
                for (Map.Entry<String, String> entry : dict.entrySet()) {
                    AStats.Log("[" + entry.getKey() + "] " + entry.getValue());
                }
            }
            if (extras == null) {
                InitializeExtras();
            }
            if (dict == null) {
                dict = new HashMap<>(extras);
            } else if (dict.size() < 8) {
                dict.putAll(extras);
            }
            FlurryAgent.logEvent(eventId, dict, timed);
        }
    }

    public static void EndTimedEvent(String eventId) {
        AStats.Log("Flurry.EndTimedEvent( " + eventId + " )");
        if (didInit) {
            FlurryAgent.endTimedEvent(eventId);
        }
    }

    private static void InitializeExtras() {
        AStats.Log("Flurry.InitializeExtras()");
        extras = new HashMap();
        Locale loc = Locale.getDefault();
        extras.put("language", loc.getLanguage());
        AStats.Log("InitializeExtras() added language: " + loc.getLanguage());
        extras.put("country", loc.getCountry());
        AStats.Log("InitializeExtras() added country: " + loc.getCountry());
        extras.put("os", "Android " + Build.VERSION.RELEASE);
        AStats.Log("InitializeExtras() added os: " + Build.VERSION.RELEASE);
    }

    public static void EndSession() {
        AStats.Log("Flurry.EndSession()");
        if (didInit) {
            String[] delta = {"length", Long.toString((System.currentTimeMillis() - startTime) / 1000)};
            LogEvent("SessionStop", delta);
            FlurryAgent.onEndSession(AStats.getPlatformEnvironment().getCurrentActivity());
            SharedPreferences prefs = AStats.getPlatformEnvironment().getCurrentActivity().getSharedPreferences(SHAREDPREF_NAME, 0);
            SharedPreferences.Editor edit = prefs.edit();
            edit.remove(SHAREDPREF_KEY_ACTIVEKEY);
            edit.commit();
        }
    }
}
