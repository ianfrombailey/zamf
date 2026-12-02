package com.chartboost.sdk.impl;

import android.content.Context;
import android.view.MotionEvent;
import android.view.OrientationEventListener;
import android.view.View;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;

// anonymous class of s, written out because proguard renamed its fields.
class s$1 extends android.view.OrientationEventListener {
    final s a;

    s$1(s a, android.content.Context p1, int p2) {
        super(p1, p2);
        this.a = a;
    }

    @Override
    public void onOrientationChanged(int orientation) {
        CBOrientation.Difference forcedOrientationDifference = Chartboost.sharedChartboost().getForcedOrientationDifference();
        if (s.a(this.a) != forcedOrientationDifference) {
            s.a(this.a, forcedOrientationDifference);
            ((s.a) s.b(this.a)).a();
            this.a.invalidate();
        }
    }
}
