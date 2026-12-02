package com.chartboost.sdk.impl;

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
class h$1 implements com.chartboost.sdk.Libraries.e.b {
    final h a;

    h$1(h a) {
        this.a = a;
    }

    @Override
    public void a(com.chartboost.sdk.Libraries.a$a c0000a, Bundle bundle) {
        com.chartboost.sdk.impl.h.e(this.a).put(bundle.getInt("index"), c0000a);
        com.chartboost.sdk.impl.h.a(this.a, c0000a);
    }
}
