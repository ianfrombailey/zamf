package com.chartboost.sdk.impl;

import static com.chartboost.sdk.impl.a.c.CBImpressionTypeInterstitial;
import static com.chartboost.sdk.impl.a.c.CBImpressionTypeMoreApps;
import android.content.Intent;
import android.net.Uri;
import com.chartboost.sdk.Chartboost;
import java.util.Date;
import org.json.JSONObject;

// anonymous class of a, written out because proguard renamed its fields.
class a$3 implements com.chartboost.sdk.b.c {
    final a a;
    private final a b;

    a$3(a a, a b) {
        this.a = a;
        this.b = b;
    }

    @Override
    public void a(String str2, JSONObject jSONObject2) {
        if (str2 == null) {
            str2 = this.b.a.optString("link");
        }
        String strOptString = this.b.a.optString("deep-link");
        if (strOptString != null && !strOptString.equals("")) {
            try {
                if (Chartboost.sharedChartboost().getContext().getPackageManager().queryIntentActivities(new Intent("android.intent.action.VIEW", Uri.parse(strOptString)), 65536).size() > 0) {
                    str2 = strOptString;
                }
            } catch (Exception e) {
            }
        }
        this.b.g.a(this.b, str2, jSONObject2);
    }
}
