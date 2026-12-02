package com.chartboost.sdk.impl;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.ColorFilter;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.drawable.Drawable;
import android.widget.Button;

// anonymous class of f, written out because proguard renamed its fields.
class f$1 extends android.graphics.drawable.Drawable {
    final f b;

    f$1(f b) {
        this.b = b;
    }

    boolean a = false;

    @Override
    public void draw(Canvas canvas) {
        float f2 = this.b.getContext().getResources().getDisplayMetrics().density;
        boolean z = false;
        for (int i : getState()) {
            if (i == 16842919) {
                z = true;
            }
        }
        float f3 = 6.0f * f2;
        com.chartboost.sdk.impl.f.a(this.b).reset();
        com.chartboost.sdk.impl.f.b(this.b).set(getBounds());
        com.chartboost.sdk.impl.f.a(this.b).addRoundRect(com.chartboost.sdk.impl.f.b(this.b), f3, f3, Path.Direction.CW);
        com.chartboost.sdk.impl.f.c(this.b);
        com.chartboost.sdk.impl.f.d(this.b).setShader(z ? com.chartboost.sdk.impl.f.e(this.b) : com.chartboost.sdk.impl.f.f(this.b));
        canvas.drawPath(com.chartboost.sdk.impl.f.a(this.b), com.chartboost.sdk.impl.f.d(this.b));
        float f4 = 1.0f * f2;
        com.chartboost.sdk.impl.f.g(this.b).reset();
        com.chartboost.sdk.impl.f.b(this.b).inset(f4 / 2.0f, f4 / 2.0f);
        com.chartboost.sdk.impl.f.g(this.b).addRoundRect(com.chartboost.sdk.impl.f.b(this.b), f3, f3, Path.Direction.CW);
        com.chartboost.sdk.impl.f.h(this.b).reset();
        com.chartboost.sdk.impl.f.b(this.b).offset(0.0f, f4 / 2.0f);
        com.chartboost.sdk.impl.f.h(this.b).addRoundRect(com.chartboost.sdk.impl.f.b(this.b), f3, f3, Path.Direction.CW);
        if (!z) {
            com.chartboost.sdk.impl.f.i(this.b).setColor(-1);
            canvas.drawPath(com.chartboost.sdk.impl.f.h(this.b), com.chartboost.sdk.impl.f.i(this.b));
        }
        com.chartboost.sdk.impl.f.i(this.b).setColor(-4496384);
        canvas.drawPath(com.chartboost.sdk.impl.f.g(this.b), com.chartboost.sdk.impl.f.i(this.b));
    }

    @Override
    public void setAlpha(int alpha) {
        com.chartboost.sdk.impl.f.i(this.b).setAlpha(alpha);
        com.chartboost.sdk.impl.f.d(this.b).setAlpha(alpha);
    }

    @Override
    public void setColorFilter(ColorFilter cf) {
        com.chartboost.sdk.impl.f.i(this.b).setColorFilter(cf);
        com.chartboost.sdk.impl.f.d(this.b).setColorFilter(cf);
    }

    @Override
    public int getOpacity() {
        return 1;
    }

    @Override
    protected boolean onStateChange(int[] states) {
        boolean z = false;
        for (int i : states) {
            if (i == 16842919) {
                z = true;
            }
        }
        if (this.a == z) {
            return false;
        }
        this.a = z;
        invalidateSelf();
        return true;
    }

    @Override
    public boolean isStateful() {
        return true;
    }
}
