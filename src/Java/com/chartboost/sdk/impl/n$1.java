package com.chartboost.sdk.impl;

import static com.chartboost.sdk.impl.n.b.CBAnimationTypeBounce;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypeNone;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypePerspectiveRotate;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypePerspectiveZoom;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypeSlideFromBottom;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypeSlideFromTop;
import static com.chartboost.sdk.impl.n.b.values;
import android.view.View;
import android.view.ViewTreeObserver;
import android.view.animation.AlphaAnimation;
import android.view.animation.Animation;
import android.view.animation.AnimationSet;
import android.view.animation.ScaleAnimation;
import android.view.animation.TranslateAnimation;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;

// anonymous class of n, written out because proguard renamed its fields.
class n$1 implements android.view.ViewTreeObserver.OnGlobalLayoutListener {
    private final android.view.View a;
    private final com.chartboost.sdk.impl.n.b b;
    private final a c;
    private final com.chartboost.sdk.impl.n.a d;
    private final Boolean e;

    n$1(android.view.View a, com.chartboost.sdk.impl.n.b b, a c, com.chartboost.sdk.impl.n.a d, Boolean e) {
        this.a = a;
        this.b = b;
        this.c = c;
        this.d = d;
        this.e = e;
    }

    @Override
    public void onGlobalLayout() {
        this.a.getViewTreeObserver().removeGlobalOnLayoutListener(this);
        n.a(this.b, this.c, this.d, this.e);
    }
}
