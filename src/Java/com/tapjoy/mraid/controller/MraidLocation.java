package com.tapjoy.mraid.controller;

import android.content.Context;
import android.location.Location;
import android.location.LocationManager;
import com.tapjoy.TJAdUnitConstants;
import com.tapjoy.TapjoyLog;
import com.tapjoy.mraid.listener.Loc;
import com.tapjoy.mraid.view.MraidView;
import java.util.Iterator;
import java.util.List;

public class MraidLocation extends Abstract {
    private static final String TAG = "MRAID Location";
    final int INTERVAL;
    private boolean allowLocationServices;
    private boolean hasPermission;
    private Loc mGps;
    private int mLocListenerCount;
    private LocationManager mLocationManager;
    private Loc mNetwork;

    public MraidLocation(MraidView adView, Context context) {
        super(adView, context);
        this.hasPermission = false;
        this.INTERVAL = 1000;
        this.allowLocationServices = false;
        try {
            this.mLocationManager = (LocationManager) context.getSystemService(Context.LOCATION_SERVICE);
            if (this.mLocationManager.getProvider("gps") != null) {
                this.mGps = new Loc(context, 1000, this, "gps");
            }
            if (this.mLocationManager.getProvider(TJAdUnitConstants.String.NETWORK) != null) {
                this.mNetwork = new Loc(context, 1000, this, TJAdUnitConstants.String.NETWORK);
            }
            this.hasPermission = true;
        } catch (SecurityException e) {
        }
    }

    public void allowLocationServices(boolean flag) {
        this.allowLocationServices = flag;
    }

    public boolean allowLocationServices() {
        return this.allowLocationServices;
    }

    private static String formatLocation(Location loc) {
        return "{ lat: " + loc.getLatitude() + ", lon: " + loc.getLongitude() + ", acc: " + loc.getAccuracy() + "}";
    }

    public String getLocation() {
        TapjoyLog.d(TAG, "getLocation: hasPermission: " + this.hasPermission);
        if (!this.hasPermission) {
            return null;
        }
        List<String> providers = this.mLocationManager.getProviders(true);
        Iterator<String> provider = providers.iterator();
        Location lastKnown = null;
        while (provider.hasNext() && (lastKnown = this.mLocationManager.getLastKnownLocation(provider.next())) == null) {
        }
        TapjoyLog.d(TAG, "getLocation: " + lastKnown);
        if (lastKnown != null) {
            return formatLocation(lastKnown);
        }
        return null;
    }

    public void startLocationListener() {
        if (this.mLocListenerCount == 0) {
            if (this.mNetwork != null) {
                this.mNetwork.start();
            }
            if (this.mGps != null) {
                this.mGps.start();
            }
        }
        this.mLocListenerCount++;
    }

    public void stopLocationListener() {
        this.mLocListenerCount--;
        if (this.mLocListenerCount == 0) {
            if (this.mNetwork != null) {
                this.mNetwork.stop();
            }
            if (this.mGps != null) {
                this.mGps.stop();
            }
        }
    }

    public void success(Location loc) {
        String script = "window.mraidview.fireChangeEvent({ location: " + formatLocation(loc) + "})";
        TapjoyLog.d(TAG, script);
        this.mMraidView.injectMraidJavaScript(script);
    }

    public void fail() {
        TapjoyLog.e(TAG, "Location can't be determined");
        this.mMraidView.injectMraidJavaScript("window.mraidview.fireErrorEvent(\"Location cannot be identified\", \"OrmmaLocationController\")");
    }

    @Override
    public void stopAllListeners() {
        this.mLocListenerCount = 0;
        try {
            this.mGps.stop();
        } catch (Exception e) {
        }
        try {
            this.mNetwork.stop();
        } catch (Exception e2) {
        }
    }
}
