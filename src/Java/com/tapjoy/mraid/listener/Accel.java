package com.tapjoy.mraid.listener;

import android.content.Context;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import com.tapjoy.mraid.controller.MraidSensor;
import java.util.List;

public class Accel implements SensorEventListener {
    private static final int FORCE_THRESHOLD = 1000;
    private static final int SHAKE_COUNT = 2;
    private static final int SHAKE_DURATION = 2000;
    private static final int SHAKE_TIMEOUT = 500;
    private static final int TIME_THRESHOLD = 100;
    private boolean bAccReady;
    private boolean bMagReady;
    String mKey;
    private long mLastForce;
    private long mLastShake;
    private long mLastTime;
    private float[] mMagVals;
    MraidSensor mSensorController;
    private int mShakeCount;
    private SensorManager sensorManager;
    int registeredTiltListeners = 0;
    int registeredShakeListeners = 0;
    int registeredHeadingListeners = 0;
    private int mSensorDelay = 3;
    private float[] mAccVals = {0.0f, 0.0f, 0.0f};
    private float[] mLastAccVals = {0.0f, 0.0f, 0.0f};
    private float[] mActualOrientation = {-1.0f, -1.0f, -1.0f};

    public Accel(Context ctx, MraidSensor sensorController) {
        this.mSensorController = sensorController;
        this.sensorManager = (SensorManager) ctx.getSystemService("sensor");
    }

    public void setSensorDelay(int delay) {
        this.mSensorDelay = delay;
        if (this.registeredTiltListeners > 0 || this.registeredShakeListeners > 0) {
            stop();
            start();
        }
    }

    public void startTrackingTilt() {
        if (this.registeredTiltListeners == 0) {
            start();
        }
        this.registeredTiltListeners++;
    }

    public void stopTrackingTilt() {
        if (this.registeredTiltListeners > 0) {
            int i = this.registeredTiltListeners - 1;
            this.registeredTiltListeners = i;
            if (i == 0) {
                stop();
            }
        }
    }

    public void startTrackingShake() {
        if (this.registeredShakeListeners == 0) {
            setSensorDelay(1);
            start();
        }
        this.registeredShakeListeners++;
    }

    public void stopTrackingShake() {
        if (this.registeredShakeListeners > 0) {
            int i = this.registeredShakeListeners - 1;
            this.registeredShakeListeners = i;
            if (i == 0) {
                setSensorDelay(3);
                stop();
            }
        }
    }

    public void startTrackingHeading() {
        if (this.registeredHeadingListeners == 0) {
            startMag();
        }
        this.registeredHeadingListeners++;
    }

    private void startMag() {
        List<Sensor> list = this.sensorManager.getSensorList(2);
        if (list.size() > 0) {
            this.sensorManager.registerListener(this, list.get(0), this.mSensorDelay);
            start();
        }
    }

    public void stopTrackingHeading() {
        if (this.registeredHeadingListeners > 0) {
            int i = this.registeredHeadingListeners - 1;
            this.registeredHeadingListeners = i;
            if (i == 0) {
                stop();
            }
        }
    }

    private void start() {
        List<Sensor> list = this.sensorManager.getSensorList(1);
        if (list.size() > 0) {
            this.sensorManager.registerListener(this, list.get(0), this.mSensorDelay);
        }
    }

    public void stop() {
        if (this.registeredHeadingListeners == 0 && this.registeredShakeListeners == 0 && this.registeredTiltListeners == 0) {
            this.sensorManager.unregisterListener(this);
        }
    }

    @Override
    public void onAccuracyChanged(Sensor sensor, int accuracy) {
    }

    @Override
    public void onSensorChanged(SensorEvent event) {
        switch (event.sensor.getType()) {
            case 1:
                this.mLastAccVals = this.mAccVals;
                this.mAccVals = (float[]) event.values.clone();
                this.bAccReady = true;
                break;
            case 2:
                this.mMagVals = (float[]) event.values.clone();
                this.bMagReady = true;
                break;
        }
        if (this.mMagVals != null && this.mAccVals != null && this.bAccReady && this.bMagReady) {
            this.bAccReady = false;
            this.bMagReady = false;
            float[] R = new float[9];
            float[] I = new float[9];
            SensorManager.getRotationMatrix(R, I, this.mAccVals, this.mMagVals);
            this.mActualOrientation = new float[3];
            SensorManager.getOrientation(R, this.mActualOrientation);
            this.mSensorController.onHeadingChange(this.mActualOrientation[0]);
        }
        if (event.sensor.getType() == 1) {
            long now = System.currentTimeMillis();
            if (now - this.mLastForce > 500) {
                this.mShakeCount = 0;
            }
            if (now - this.mLastTime > 100) {
                long diff = now - this.mLastTime;
                float speed = (Math.abs(((((this.mAccVals[0] + this.mAccVals[1]) + this.mAccVals[2]) - this.mLastAccVals[0]) - this.mLastAccVals[1]) - this.mLastAccVals[2]) / diff) * 10000.0f;
                if (speed > 1000.0f) {
                    int i = this.mShakeCount + 1;
                    this.mShakeCount = i;
                    if (i >= 2 && now - this.mLastShake > 2000) {
                        this.mLastShake = now;
                        this.mShakeCount = 0;
                        this.mSensorController.onShake();
                    }
                    this.mLastForce = now;
                }
                this.mLastTime = now;
                this.mSensorController.onTilt(this.mAccVals[0], this.mAccVals[1], this.mAccVals[2]);
            }
        }
    }

    public float getHeading() {
        return this.mActualOrientation[0];
    }

    public void stopAllListeners() {
        this.registeredTiltListeners = 0;
        this.registeredShakeListeners = 0;
        this.registeredHeadingListeners = 0;
        try {
            stop();
        } catch (Exception e) {
        }
    }
}
