package com.chartboost.sdk;

import static com.chartboost.sdk.impl.a.c.CBImpressionTypeInterstitial;
import static com.chartboost.sdk.impl.a.c.CBImpressionTypeMoreApps;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateCached;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateDisplayedByDefaultController;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateOther;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForCaching;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDisplay;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Handler;
import android.util.Log;
import com.chartboost.sdk.Libraries.CBOrientation;
import com.chartboost.sdk.Libraries.d;
import com.chartboost.sdk.Libraries.e;
import com.chartboost.sdk.impl.j;
import com.chartboost.sdk.impl.k;
import com.chartboost.sdk.impl.l;
import com.chartboost.sdk.impl.m;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.TimeUnit;
import org.json.JSONException;
import org.json.JSONObject;

// anonymous class of Chartboost, written out because proguard renamed its fields.
class Chartboost$3 implements com.chartboost.sdk.impl.j.c {
    final Chartboost a;

    Chartboost$3(Chartboost a) {
        this.a = a;
    }

    @Override
    public void a(k kVar) {
        if (kVar.b.equals("get")) {
            Chartboost.a(this.a, CBImpressionTypeInterstitial, kVar.e.optString("location", "Default"));
        } else if (kVar.b.equals("more")) {
            Chartboost.a(this.a, CBImpressionTypeMoreApps, kVar.e.optString("location", "Default"));
        }
        com.chartboost.sdk.a aVarA = Chartboost.a(this.a);
        if (aVarA != null && aVarA.a()) {
            aVarA.a(true);
        }
    }

    @Override
    public void a(JSONObject jSONObject, k kVar) {
        if (kVar.h != null) {
            kVar.h.a(jSONObject);
        }
    }
}
