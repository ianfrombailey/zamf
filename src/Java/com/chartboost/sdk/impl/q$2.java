package com.chartboost.sdk.impl;

import android.app.Activity;
import android.content.Context;
import android.database.DataSetObserver;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputMethodManager;
import android.widget.BaseAdapter;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import java.util.ArrayList;
import java.util.List;

// anonymous class of q, written out because proguard renamed its fields.
class q$2 implements android.view.View.OnTouchListener {
    final q a;

    q$2(q a) {
        this.a = a;
    }

    @Override
    public boolean onTouch(View view, MotionEvent ev) {
        try {
            View currentFocus = ((Activity) q.a(this.a).getContext()).getCurrentFocus();
            if (currentFocus != null) {
                ((InputMethodManager) q.a(this.a).getContext().getSystemService(Context.INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(currentFocus.getApplicationWindowToken(), 0);
            }
        } catch (Exception e) {
        }
        return false;
    }
}
