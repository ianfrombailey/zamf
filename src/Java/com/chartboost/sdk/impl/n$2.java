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
class n$2 implements android.view.animation.Animation.AnimationListener {
    private final com.chartboost.sdk.impl.n.a a;
    private final a b;

    n$2(com.chartboost.sdk.impl.n.a a, a b) {
        this.a = a;
        this.b = b;
    }

    @Override
    public void onAnimationEnd(Animation animation) {
        if (this.a != null) {
            this.a.a(this.b);
        }
    }

    @Override
    public void onAnimationRepeat(Animation animation) {
    }

    @Override
    public void onAnimationStart(Animation animation) {
    }
}
