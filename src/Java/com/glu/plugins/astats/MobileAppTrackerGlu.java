package com.glu.plugins.astats;

import android.content.Context;
import android.content.SharedPreferences;
import com.mobileapptracker.MobileAppTracker;
import java.util.Date;
import java.util.Timer;
import java.util.TimerTask;

public class MobileAppTrackerGlu {
    private static final String ADVERTISER_ID = "2376";
    private static final String EVENT_PROPERTY_PREFIX = "handled_";
    public static final long FIFTEEN_MINS = 900000;
    public static final long SIXTY_MINS = 3600000;
    public static final long THIRTY_MINS = 1800000;
    private static final String TIME_PROPERTY = "time";
    private static long cumilitiveTime;
    private static Timer matTimer;
    private static MobileAppTracker mobileAppTracker;
    private static SharedPreferences properties;
    private static long startTime;

    public static void init(final String packageName, final String conversionKey) {
        AStats.Log("MobileAppTracker.init( " + packageName + ", " + conversionKey + " )");
        if (packageName == null || packageName.equals("") || conversionKey == null || conversionKey.equals("")) {
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("**********                WARNING                **********");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("MAT is disabled, because no keys were passed in.");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            AStats.LogError("***********************************************************");
            return;
        }
        final Context context = AStats.getPlatformEnvironment().getCurrentActivity();
        if (context == null) {
            throw new IllegalStateException("No current activity");
        }
        properties = context.getSharedPreferences("astats_mat", 0);
        AStats.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                MobileAppTrackerGlu.mobileAppTracker = new MobileAppTracker(context, MobileAppTrackerGlu.ADVERTISER_ID, conversionKey);
                MobileAppTrackerGlu.mobileAppTracker.setDebugMode(AStats.DEBUG);
                MobileAppTrackerGlu.mobileAppTracker.setPackageName(packageName);
                MobileAppTrackerGlu.mobileAppTracker.trackInstall();
                MobileAppTrackerGlu.trackOpens();
            }
        });
    }

    public static void trackOpens() {
        AStats.Log("MobileAppTracker.trackOpens()");
        if (mobileAppTracker != null) {
            mobileAppTracker.trackAction("open");
        }
    }

    public static void trackAction(String eventName) {
        AStats.Log("MobileAppTracker.trackAction( " + eventName + ")");
        if (mobileAppTracker != null) {
            if (AStats.DEBUG && (eventName == null || eventName.equals(""))) {
                AStats.Log("Error - eventName cannot be null or empty.");
            }
            mobileAppTracker.trackAction(eventName);
        }
    }

    public static void trackAction(String eventId, String price, String currency) {
        trackAction(eventId, Float.parseFloat(price), currency);
    }

    public static void trackAction(String eventId, float price, String currency) {
        AStats.Log("MobileAppTracker.trackAction( " + eventId + ", " + price + ", " + currency + " )");
        if (mobileAppTracker != null) {
            mobileAppTracker.trackAction(eventId, price, currency);
        }
    }

    public static long getCumulativeTime() {
        if (properties == null) {
            AStats.Log("MobileAppTracker.getCumulativeTime() -> unknown");
            return 0L;
        }
        long ret = properties.getLong("time", 0L);
        AStats.Log("MobileAppTracker.getCumulativeTime() -> " + ret);
        return ret;
    }

    public static void setCumulativeTime(long time) {
        if (properties != null) {
            AStats.Log("MobileAppTracker.setCumulativeTime( " + time + " )");
            SharedPreferences.Editor editor = properties.edit();
            editor.putLong("time", time);
            editor.commit();
        }
    }

    public static boolean isEventHandled(String id) {
        if (properties == null) {
            AStats.Log("MobileAppTracker.isEventHandled( " + id + " ) -> unknown");
            return false;
        }
        String key = getEventPropertyName(id);
        boolean ret = properties.getBoolean(key, false);
        AStats.Log("MobileAppTracker.isEventHandled( " + id + " ) -> " + ret);
        return ret;
    }

    public static void setEventHandled(String id, boolean handled) {
        AStats.Log("MobileAppTracker.setEventHandled( " + id + ", " + handled + " )");
        if (properties != null) {
            SharedPreferences.Editor editor = properties.edit();
            String key = getEventPropertyName(id);
            if (handled) {
                editor.putBoolean(key, true);
            } else {
                editor.remove(key);
            }
            editor.commit();
        }
    }

    private static String getEventPropertyName(String id) {
        return EVENT_PROPERTY_PREFIX + id;
    }

    public static void onResume() {
        startTime = System.currentTimeMillis();
        cumilitiveTime = getCumulativeTime();
        matTimer = new Timer();
        if (!isEventHandled("event_15") && cumilitiveTime <= 900000) {
            TimerTask event_15 = new TimerTask() {
                @Override
                public void run() {
                    MobileAppTrackerGlu.trackAction("event_15");
                    MobileAppTrackerGlu.setEventHandled("event_15", true);
                }
            };
            matTimer.schedule(event_15, new Date((startTime + 900000) - cumilitiveTime));
        }
        if (!isEventHandled("event_30") && cumilitiveTime <= 1800000) {
            TimerTask event_30 = new TimerTask() {
                @Override
                public void run() {
                    MobileAppTrackerGlu.trackAction("event_30");
                    MobileAppTrackerGlu.setEventHandled("event_30", true);
                }
            };
            matTimer.schedule(event_30, new Date((startTime + 1800000) - cumilitiveTime));
        }
        if (!isEventHandled("event_60") && cumilitiveTime <= 3600000) {
            TimerTask event_60 = new TimerTask() {
                @Override
                public void run() {
                    MobileAppTrackerGlu.trackAction("event_60");
                    MobileAppTrackerGlu.setEventHandled("event_60", true);
                }
            };
            matTimer.schedule(event_60, new Date((startTime + 3600000) - cumilitiveTime));
        }
    }

    public static void onPause() {
        setCumulativeTime((cumilitiveTime + System.currentTimeMillis()) - startTime);
        if (matTimer != null) {
            matTimer.cancel();
            matTimer = null;
        }
    }
}
