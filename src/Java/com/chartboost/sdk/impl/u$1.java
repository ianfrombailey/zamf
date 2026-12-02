package com.chartboost.sdk.impl;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.os.Handler;
import android.view.View;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;
import java.lang.reflect.Method;

// anonymous class of u, written out because proguard renamed its fields.
class u$1 implements Runnable {
    final u a;

    u$1(u a) {
        this.a = a;
    }

    @Override
    public void run() {
        CBOrientation.Difference forcedOrientationDifference = Chartboost.sharedChartboost().getForcedOrientationDifference();
        float f = this.a.getContext().getResources().getDisplayMetrics().density;
        u uVar = this.a;
        u.a(uVar, u.a(uVar) + (1.0f * f));
        float width = (forcedOrientationDifference.isOdd() ? this.a.getWidth() : this.a.getHeight()) - (f * 9.0f);
        if (u.a(this.a) > width) {
            u uVar2 = this.a;
            u.a(uVar2, u.a(uVar2) - (width * 2.0f));
        }
        if (this.a.getWindowVisibility() == 0) {
            this.a.invalidate();
        }
    }
}
