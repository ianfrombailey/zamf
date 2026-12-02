package com.tapjoy.mraid.controller;

import android.content.Context;
import com.tapjoy.TapjoyLog;
import com.tapjoy.mraid.listener.Accel;
import com.tapjoy.mraid.view.MraidView;

public class MraidSensor extends Abstract {
    private static final String TAG = "MRAID Sensor";
    final int INTERVAL;
    private Accel mAccel;
    private float mLastX;
    private float mLastY;
    private float mLastZ;

    public MraidSensor(MraidView adView, Context context) {
        super(adView, context);
        this.INTERVAL = 1000;
        this.mLastX = 0.0f;
        this.mLastY = 0.0f;
        this.mLastZ = 0.0f;
        this.mAccel = new Accel(context, this);
    }

    public void startTiltListener() {
        this.mAccel.startTrackingTilt();
    }

    public void startShakeListener() {
        this.mAccel.startTrackingShake();
    }

    public void stopTiltListener() {
        this.mAccel.stopTrackingTilt();
    }

    public void stopShakeListener() {
        this.mAccel.stopTrackingShake();
    }

    public void startHeadingListener() {
        this.mAccel.startTrackingHeading();
    }

    public void stopHeadingListener() {
        this.mAccel.stopTrackingHeading();
    }

    void stop() {
    }

    public void onShake() {
        this.mMraidView.injectMraidJavaScript("mraid.gotShake()");
    }

    public void onTilt(float x, float y, float z) {
        this.mLastX = x;
        this.mLastY = y;
        this.mLastZ = z;
        String script = "window.mraidview.fireChangeEvent({ tilt: " + getTilt() + "})";
        TapjoyLog.d(TAG, script);
        this.mMraidView.injectMraidJavaScript(script);
    }

    public String getTilt() {
        String tilt = "{ x : \"" + this.mLastX + "\", y : \"" + this.mLastY + "\", z : \"" + this.mLastZ + "\"}";
        TapjoyLog.d(TAG, "getTilt: " + tilt);
        return tilt;
    }

    public void onHeadingChange(float f) {
        String script = "window.mraidview.fireChangeEvent({ heading: " + ((int) (((double) f) * 57.29577951308232d)) + "});";
        TapjoyLog.d(TAG, script);
        this.mMraidView.injectMraidJavaScript(script);
    }

    public float getHeading() {
        TapjoyLog.d(TAG, "getHeading: " + this.mAccel.getHeading());
        return this.mAccel.getHeading();
    }

    @Override
    public void stopAllListeners() {
        this.mAccel.stopAllListeners();
    }
}
