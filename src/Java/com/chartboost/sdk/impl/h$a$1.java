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
class h$a$1 implements android.view.View.OnClickListener {
    final com.chartboost.sdk.impl.h.a a;

    h$a$1(com.chartboost.sdk.impl.h.a a) {
        this.a = a;
    }

    @Override
    public void onClick(View v) {
        if (b(this.a).a != null) {
            b(this.a).a.a();
        }
    }
}
