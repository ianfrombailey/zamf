package com.tapjoy.mraid.listener;

import android.content.Context;
import android.location.Location;
import android.location.LocationListener;
import android.location.LocationManager;
import android.os.Bundle;
import com.tapjoy.mraid.controller.MraidLocation;

public class Loc implements LocationListener {
    private LocationManager mLocMan;
    MraidLocation mOrmmaLocationController;
    private String mProvider;

    public Loc(Context c, int interval, MraidLocation ormmaLocationController, String provider) {
        this.mOrmmaLocationController = ormmaLocationController;
        this.mLocMan = (LocationManager) c.getSystemService(Context.LOCATION_SERVICE);
        this.mProvider = provider;
    }

    @Override
    public void onProviderDisabled(String provider) {
        this.mOrmmaLocationController.fail();
    }

    @Override
    public void onStatusChanged(String provider, int status, Bundle extras) {
        if (status == 0) {
            this.mOrmmaLocationController.fail();
        }
    }

    @Override
    public void onLocationChanged(Location location) {
        this.mOrmmaLocationController.success(location);
    }

    public void stop() {
        this.mLocMan.removeUpdates(this);
    }

    @Override
    public void onProviderEnabled(String provider) {
    }

    public void start() {
        this.mLocMan.requestLocationUpdates(this.mProvider, 0L, 0.0f, this);
    }
}
