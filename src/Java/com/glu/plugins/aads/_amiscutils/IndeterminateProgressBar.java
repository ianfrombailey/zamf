package com.glu.plugins.aads._amiscutils;

import android.app.Activity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.widget.LinearLayout;
import android.widget.ProgressBar;

public class IndeterminateProgressBar {
    private final Activity _activity;
    private View _view;

    public IndeterminateProgressBar(Activity activity) {
        this._activity = activity;
    }

    public synchronized void start() {
        if (this._view == null) {
            final LinearLayout ll = new LinearLayout(this._activity);
            ll.setOnTouchListener(new View.OnTouchListener() {
                @Override
                public boolean onTouch(View view, MotionEvent motionEvent) {
                    return true;
                }
            });
            ll.setGravity(17);
            ll.setLayoutParams(new ViewGroup.LayoutParams(-1, -1));
            ProgressBar pb = new ProgressBar(this._activity);
            pb.setIndeterminate(true);
            ll.addView(pb);
            this._view = ll;
            AndroidUtils.runOnUIThread(new Runnable() {
                @Override
                public void run() {
                    Window window = IndeterminateProgressBar.this._activity.getWindow();
                    window.addContentView(ll, window.getAttributes());
                }
            });
        }
    }

    public synchronized void stop() {
        if (this._view != null) {
            final View view = this._view;
            this._view = null;
            AndroidUtils.runOnUIThread(new Runnable() {
                @Override
                public void run() {
                    ViewGroup parent = (ViewGroup) view.getParent();
                    if (parent != null) {
                        parent.removeView(view);
                    }
                }
            });
        }
    }
}
