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
class Chartboost$5 implements com.chartboost.sdk.impl.k.a {
    final Chartboost a;
    private final boolean b;
    private final String c;

    Chartboost$5(Chartboost a, boolean b, String c) {
        this.a = a;
        this.b = b;
        this.c = c;
    }

    @Override
    public void a(JSONObject jSONObject) {
        Chartboost.a(Chartboost.sharedChartboost(), jSONObject, CBImpressionTypeInterstitial, this.b, this.c);
    }
}
