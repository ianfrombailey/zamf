package com.chartboost.sdk.impl;

import static com.chartboost.sdk.impl.a.c.CBImpressionTypeInterstitial;
import static com.chartboost.sdk.impl.a.c.CBImpressionTypeMoreApps;
import android.content.Intent;
import android.net.Uri;
import com.chartboost.sdk.Chartboost;
import java.util.Date;
import org.json.JSONObject;

// anonymous class of a, written out because proguard renamed its fields.
class a$2 implements com.chartboost.sdk.b.a {
    final a a;
    private final a b;

    a$2(a a, a b) {
        this.a = a;
        this.b = b;
    }

    @Override
    public void a() {
        if (this.b.g != null) {
            this.b.g.b(this.b);
        }
    }
}
