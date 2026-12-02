package com.chartboost.sdk.impl;

import android.content.Context;
import android.os.Bundle;
import android.widget.LinearLayout;
import com.chartboost.sdk.Chartboost;
import org.json.JSONObject;

public class d extends c implements h.b {
    private static int b = 100;
    private static int c = 5;
    private g d;

    public d(Context context) {
        super(context);
        this.d = new g(context);
        addView(this.d, new LinearLayout.LayoutParams(-1, -1));
    }

    @Override
    public void a(JSONObject jSONObject, int i) {
        boolean zIsPortrait = Chartboost.sharedChartboost().orientation().isPortrait();
        JSONObject jSONObjectOptJSONObject = jSONObject.optJSONObject("assets");
        if (jSONObjectOptJSONObject != null) {
            JSONObject jSONObjectOptJSONObject2 = jSONObjectOptJSONObject.optJSONObject(zIsPortrait ? "portrait" : "landscape");
            if (jSONObjectOptJSONObject2 != null) {
                Bundle bundle = new Bundle();
                bundle.putInt("index", i);
                com.chartboost.sdk.Libraries.e.a().a(jSONObjectOptJSONObject2.optString("url"), jSONObjectOptJSONObject2.optString("checksum"), null, this.d, bundle);
            }
        }
    }

    @Override
    public int a() {
        return com.chartboost.sdk.Libraries.d.a(b + (c * 2), getContext());
    }
}
