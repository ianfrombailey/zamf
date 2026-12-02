package com.glu.plugins.aads.chartboost;

import android.text.TextUtils;
import com.chartboost.sdk.Analytics.CBAnalytics;
import com.chartboost.sdk.Chartboost;
import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.glu.plugins.aads._amiscutils.AndroidUtils;
import java.util.concurrent.ExecutionException;
import org.slf4j.ext.XLogger;
import org.slf4j.ext.XLoggerFactory;

public class ChartboostGlu {
    private static final XLogger log = XLoggerFactory.getXLogger(ChartboostGlu.class);
    private static Chartboost cb = null;
    private static AAdsPlatformEnvironment platformEnvironment = null;

    public static void init(AAdsPlatformEnvironment aape, final String AppID, final String AppSecret) {
        log.entry(AppID, AppSecret);
        if (TextUtils.isEmpty(AppID) || TextUtils.isEmpty(AppSecret)) {
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("**********                WARNING                **********");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("ChartboostGlu is disabled, because no AppID/AppSecret were passed in.");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            return;
        }
        platformEnvironment = aape;
        try {
            AndroidUtils.runOnUIThreadBlocking(new Runnable() {
                @Override
                public void run() {
                    ChartboostGlu.cb = Chartboost.sharedChartboost();
                    ChartboostGlu.cb.onCreate(ChartboostGlu.platformEnvironment.getCurrentActivity(), AppID, AppSecret, null);
                    ChartboostGlu.cb.onStart(ChartboostGlu.platformEnvironment.getCurrentActivity());
                    ChartboostGlu.startSession();
                }
            });
        } catch (InterruptedException e) {
            log.error("init() was interrupted", (Throwable) e);
        } catch (ExecutionException e2) {
            log.error("init() failed", e2.getCause());
        }
    }

    public static void startSession() {
        log.entry(new Object[0]);
        if (cb == null) {
            log.error("ChartboostGlu.startSession() called before init()");
        } else {
            cb.startSession();
        }
    }

    public static void sendEvent(String eventID) {
        log.entry(eventID);
        if (cb == null) {
            log.error("ChartboostGlu.sendEvent called before init()");
        } else {
            CBAnalytics.sharedAnalytics().trackEvent(eventID);
        }
    }

    public static void show(String placement) {
        log.entry(placement);
        if (cb == null) {
            log.error("ChartboostGlu.show called before init()");
        } else {
            cb.showInterstitial(placement);
        }
    }

    public static void onDestroy() {
        log.entry(new Object[0]);
        if (cb == null) {
            log.error("ChartboostGlu.onDestroy() called before init()");
        } else {
            cb.onDestroy(platformEnvironment.getCurrentActivity());
        }
    }

    public static boolean onBackPressed() {
        if (cb == null) {
            return false;
        }
        return cb.onBackPressed();
    }
}
