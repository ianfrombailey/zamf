package com.chartboost.sdk.impl;

import android.content.Context;
import android.view.MotionEvent;
import android.view.OrientationEventListener;
import android.view.View;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;

// anonymous class of s, written out because proguard renamed its fields.
class s$2 implements android.view.View.OnTouchListener {
    final s a;

    s$2(s a) {
        this.a = a;
    }

    @Override
    public boolean onTouch(View v, MotionEvent event) {
        return true;
    }
}
