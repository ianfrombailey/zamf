package com.chartboost.sdk;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDisplay;
import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.util.DisplayMetrics;
import android.view.MotionEvent;
import android.view.View;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Libraries.e;
import com.chartboost.sdk.impl.s;
import org.json.JSONObject;

public abstract class b$b extends RelativeLayout implements s.a {
    protected boolean a;
    final b b;

    protected abstract void a(int i, int i2);

    public b$b(b bVar, Context context) {
        super(context);
        this.b = bVar;
        this.a = false;
        setFocusableInTouchMode(true);
        requestFocus();
        setOnTouchListener(new b$b$1(this));
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        if (!this.a) {
            if (Chartboost.sharedChartboost().getForcedOrientationDifference().isOdd()) {
                b(h, w);
            } else {
                b(w, h);
            }
        }
    }

    private boolean b(int i, int i2) {
        try {
            a(i, i2);
            return true;
        } catch (Exception e) {
            return false;
        }
    }

    @Override
    public void a() {
        a((Activity) getContext());
    }

    public void b() {
    }

    public boolean a(Activity activity) {
        int height;
        int width;
        try {
            width = getWidth();
            height = getHeight();
            if (width == 0 || height == 0) {
                View viewFindViewById = activity.getWindow().findViewById(16908290);
                if (viewFindViewById == null) {
                    viewFindViewById = activity.getWindow().getDecorView();
                }
                width = viewFindViewById.getWidth();
                height = viewFindViewById.getHeight();
            }
        } catch (Exception e) {
            height = 0;
            width = 0;
        }
        if (width == 0 || height == 0) {
            DisplayMetrics displayMetrics = new DisplayMetrics();
            activity.getWindowManager().getDefaultDisplay().getMetrics(displayMetrics);
            width = displayMetrics.widthPixels;
            height = displayMetrics.heightPixels;
        }
        if (!Chartboost.sharedChartboost().getForcedOrientationDifference().isOdd()) {
            int i = height;
            height = width;
            width = i;
        }
        return b(height, width);
    }
}
