package com.tapjoy.mraid.util;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import com.tapjoy.mraid.controller.Display;

public class ConfigBroadcastReceiver extends BroadcastReceiver {
    private int mLastOrientation;
    private Display mMraidDisplay;

    public ConfigBroadcastReceiver(Display mraidDisplayController) {
        this.mMraidDisplay = mraidDisplayController;
        this.mLastOrientation = this.mMraidDisplay.getOrientation();
    }

    @Override
    public void onReceive(Context context, Intent intent) {
        int orientation;
        String action = intent.getAction();
        if (action.equals("android.intent.action.CONFIGURATION_CHANGED") && (orientation = this.mMraidDisplay.getOrientation()) != this.mLastOrientation) {
            this.mLastOrientation = orientation;
            this.mMraidDisplay.onOrientationChanged(this.mLastOrientation);
        }
    }
}
