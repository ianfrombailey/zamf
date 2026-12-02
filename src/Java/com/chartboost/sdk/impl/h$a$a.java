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

public class h$a$a extends ArrayAdapter {
    Context a;
    final h.a b;

    @Override
    public Object getItem(int i) {
        return a(i);
    }

    static h.a a(h$a$a c0005a) {
        return c0005a.b;
    }

    public h$a$a(h.a aVar, Context context) {
        super(context, 0, h.a(b(aVar)));
        this.b = aVar;
        this.a = context;
    }

    @Override
    public View getView(int position, View convertView, ViewGroup parent) {
        t tVar;
        CBOrientation.Difference forcedOrientationDifference = Chartboost.sharedChartboost().getForcedOrientationDifference();
        if (forcedOrientationDifference.isReverse()) {
            position = (getCount() - 1) - position;
        }
        final JSONObject jSONObjectA = a(position);
        String strOptString = jSONObjectA.optString("type", "");
        h.b iVar = null;
        if (convertView == null) {
            if (strOptString.equals("featured")) {
                iVar = new d(this.a);
            } else if (strOptString.equals("regular")) {
                iVar = new e(this.a);
            } else if (strOptString.equals("webview")) {
                iVar = new i(this.a);
            }
            tVar = new t(this.a, (View) iVar);
        } else {
            tVar = (t) convertView;
            iVar = (h.b) tVar.a();
        }
        iVar.a(jSONObjectA, position);
        com.chartboost.sdk.impl.c cVar = (com.chartboost.sdk.impl.c) iVar;
        if (forcedOrientationDifference.isOdd()) {
            tVar.setLayoutParams(new AbsListView.LayoutParams(iVar.a(), -1));
        } else {
            tVar.setLayoutParams(new AbsListView.LayoutParams(-1, iVar.a()));
        }
        View.OnClickListener onClickListener = new h$a$a$1(this, jSONObjectA);
        cVar.a = onClickListener;
        cVar.setOnClickListener(onClickListener);
        if (iVar instanceof e) {
            ((e) iVar).b.setOnClickListener(onClickListener);
        }
        return tVar;
    }

    @Override
    public int getCount() {
        return h.a(b(this.b)).size();
    }

    public JSONObject a(int i) {
        return (JSONObject) h.a(b(this.b)).get(i);
    }
}
