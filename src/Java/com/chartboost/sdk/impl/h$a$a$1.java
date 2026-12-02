package com.chartboost.sdk.impl;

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
class h$a$a$1 implements android.view.View.OnClickListener {
    final h$a$a a;
    private final org.json.JSONObject b;

    h$a$a$1(h$a$a a, org.json.JSONObject b) {
        this.a = a;
        this.b = b;
    }

    @Override
    public void onClick(View v) {
        String strOptString2 = this.b.optString("deep-link");
        if (strOptString2 == null || strOptString2.equals("")) {
            strOptString2 = this.b.optString("link");
        }
        if (b(h$a$a.a(this.a)).b != null) {
            b(h$a$a.a(this.a)).b.a(strOptString2, this.b);
        }
    }
}
