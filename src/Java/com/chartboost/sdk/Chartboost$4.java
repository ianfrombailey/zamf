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
class Chartboost$4 implements com.chartboost.sdk.impl.k.a {
    final Chartboost a;

    Chartboost$4(Chartboost a) {
        this.a = a;
    }

    @Override
    public void a(JSONObject jSONObject) {
        String strOptString;
        if (com.chartboost.sdk.Libraries.d.a(this.a.getContext()) && (strOptString = jSONObject.optString("latest-sdk-version")) != null && !strOptString.equals("") && !strOptString.equals("3.1.5")) {
            Log.w("Chartboost", String.format("WARNING: you have an outdated version of the SDK (Current: %s, Latest: %s). Get the latest version at chartboost.com/support/sdk#android", strOptString, "3.1.5"));
        }
    }
}
