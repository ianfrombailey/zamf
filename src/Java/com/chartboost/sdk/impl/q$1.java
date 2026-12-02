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
class q$1 extends android.database.DataSetObserver {
    final q a;

    q$1(q a) {
        this.a = a;
    }

    @Override
    public void onChanged() {
        LinearLayout.LayoutParams layoutParams;
        int childCount = q.a(this.a).getChildCount();
        for (int i = 0; i < childCount; i++) {
            List list = (List) q.b(this.a).get(((Integer) q.c(this.a).get(i)).intValue());
            List list2 = (List) q.d(this.a).get(((Integer) q.c(this.a).get(i)).intValue());
            View childAt = q.a(this.a).getChildAt(i);
            list.remove(childAt);
            list2.add(childAt);
        }
        q.c(this.a).clear();
        q.a(this.a).removeAllViews();
        int count = q.e(this.a).getCount();
        for (int i2 = 0; i2 < count; i2++) {
            int itemViewType = q.e(this.a).getItemViewType(i2);
            List list3 = (List) q.b(this.a).get(itemViewType);
            List list4 = (List) q.d(this.a).get(itemViewType);
            q.c(this.a).add(Integer.valueOf(itemViewType));
            View view = null;
            if (!list4.isEmpty()) {
                view = (View) list4.get(0);
                list4.remove(0);
            }
            View view2 = q.e(this.a).getView(i2, view, q.a(this.a));
            list3.add(view2);
            if (q.f(this.a) == 0) {
                layoutParams = new LinearLayout.LayoutParams(-2, -1);
            } else {
                layoutParams = new LinearLayout.LayoutParams(-1, -2);
            }
            if (i2 < count - 1) {
                layoutParams.setMargins(0, 0, 0, 1);
            }
            q.a(this.a).addView(view2, layoutParams);
        }
        q.a(this.a).requestLayout();
    }
}
