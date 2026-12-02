package com.chartboost.sdk.impl;

import android.content.Context;
import android.view.MotionEvent;
import android.view.OrientationEventListener;
import android.view.View;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;

public class s extends RelativeLayout {
    private View a;
    private o b;
    private OrientationEventListener c;
    private CBOrientation.Difference d;

    public interface a {
        void a();
    }

    static View b(s sVar) {
        return sVar.a;
    }

    static CBOrientation.Difference a(s sVar) {
        return sVar.d;
    }

    static void a(s sVar, CBOrientation.Difference difference) {
        sVar.d = difference;
    }

    public s(Context context, a aVar) {
        super(context);
        this.d = null;
        this.a = (View) aVar;
        this.b = new o(context);
        addView(this.b, new RelativeLayout.LayoutParams(-1, -1));
        addView(this.a, new RelativeLayout.LayoutParams(-1, -1));
        this.d = Chartboost.sharedChartboost().getForcedOrientationDifference();
        this.c = new s$1(this, context, 3);
        this.c.enable();
        setOnTouchListener(new s$2(this));
    }

    public void a() {
        if (this.c != null) {
            this.c.disable();
        }
        this.c = null;
    }

    @Override
    public boolean onTouchEvent(MotionEvent ev) {
        return true;
    }

    public o b() {
        return this.b;
    }

    public View c() {
        return this.a;
    }
}
