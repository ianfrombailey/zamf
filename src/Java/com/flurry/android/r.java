package com.flurry.android;

import android.app.Dialog;
import android.content.Context;
import android.view.MotionEvent;

final class r extends Dialog {
    private cs I;

    r(cs csVar, Context context, int i) {
        super(context, i);
        this.I = csVar;
    }

    @Override
    public final boolean dispatchTouchEvent(MotionEvent motionEvent) {
        if (bn.k(this.I.dW) == null) {
            return false;
        }
        return bn.k(this.I.dW).dispatchTouchEvent(motionEvent);
    }

    @Override
    public final boolean dispatchTrackballEvent(MotionEvent motionEvent) {
        if (bn.k(this.I.dW) == null) {
            return false;
        }
        return bn.k(this.I.dW).dispatchTrackballEvent(motionEvent);
    }
}
