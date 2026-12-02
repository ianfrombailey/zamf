package com.chartboost.sdk.impl;

import static com.chartboost.sdk.impl.h.a.a;
import static com.chartboost.sdk.impl.h.a.b;

import android.content.Context;
import android.graphics.Shader;
import android.graphics.drawable.BitmapDrawable;
import android.os.Bundle;
import android.util.SparseArray;
import android.view.View;
import android.view.ViewGroup;
import android.widget.AbsListView;
import android.widget.ArrayAdapter;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

// anonymous class of h, written out because proguard renamed its fields.
class h$a$2 implements Runnable {
    final com.chartboost.sdk.impl.h.a a;
    private final com.chartboost.sdk.Libraries.CBOrientation.Difference b;

    h$a$2(com.chartboost.sdk.impl.h.a a, com.chartboost.sdk.Libraries.CBOrientation.Difference b) {
        this.a = a;
        this.b = b;
    }

    @Override
    public void run() {
        try {
            a(this.a, true);
            this.a.requestLayout();
            a(this.a).a().requestLayout();
            a(this.a).b().requestLayout();
            a(this.a, false);
            if (this.b == CBOrientation.Difference.ANGLE_180 || this.b == CBOrientation.Difference.ANGLE_90) {
                a(this.a).c();
            }
        } catch (Exception e) {
        }
    }
}
