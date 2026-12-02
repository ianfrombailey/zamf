package com.chartboost.sdk.impl;

import android.content.Context;
import android.graphics.drawable.GradientDrawable;
import android.view.View;
import android.view.animation.AlphaAnimation;
import android.widget.RelativeLayout;

public class o extends RelativeLayout {
    public a a;
    private boolean b;

    static boolean a(o oVar) {
        return oVar.b;
    }

    public o(Context context) {
        super(context);
        this.a = new a(this, context);
        this.a.setLayoutParams(new RelativeLayout.LayoutParams(-1, -1));
        addView(this.a);
        setFocusable(false);
    }

    public void a(View view) {
        AlphaAnimation alphaAnimation = new AlphaAnimation(0.0f, 1.0f);
        alphaAnimation.setDuration(510L);
        alphaAnimation.setFillAfter(true);
        view.startAnimation(alphaAnimation);
    }

    public void a() {
        a(this.a);
    }

    public void a(boolean z) {
        this.b = z;
        this.a.a();
    }

    private static class a extends View {
        final o a;

        public a(o a, Context context) {
            super(context);
            this.a = a;
            setFocusable(false);
        }

        @Override
        protected void onSizeChanged(int w, int h, int oldw, int oldh) {
            super.onSizeChanged(w, h, oldw, oldh);
            a();
        }

        public void a() {
            GradientDrawable gradientDrawable = new GradientDrawable(GradientDrawable.Orientation.TL_BR, new int[]{o.a(this.a) ? -872415232 : -2013265920, o.a(this.a) ? -2013265920 : -872415232});
            gradientDrawable.setGradientType(1);
            gradientDrawable.setGradientRadius(Math.min(getWidth(), getHeight()) / 2.0f);
            gradientDrawable.setGradientCenter(getWidth() / 2.0f, getHeight() / 2.0f);
            setBackgroundDrawable(gradientDrawable);
        }
    }
}
