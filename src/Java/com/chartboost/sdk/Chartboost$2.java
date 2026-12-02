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
class Chartboost$2 implements com.chartboost.sdk.impl.a$a {
    final Chartboost a;

    Chartboost$2(Chartboost a) {
        this.a = a;
    }

    @Override
    public void a(com.chartboost.sdk.impl.a aVar) {
        if (aVar.c == CBImpressionStateWaitingForDisplay) {
            aVar.c = CBImpressionStateOther;
            if (aVar.d == CBImpressionTypeInterstitial) {
                Chartboost.a(this.a, aVar);
                return;
            } else {
                if (aVar.d == CBImpressionTypeMoreApps) {
                    Chartboost.b(this.a, aVar);
                    return;
                }
                return;
            }
        }
        if (aVar.c == CBImpressionStateWaitingForCaching) {
            if (aVar.d == CBImpressionTypeInterstitial && aVar.e != null) {
                Chartboost.b(this.a).put(aVar.e, aVar);
                if (this.a.getDelegate() != null) {
                    this.a.getDelegate().didCacheInterstitial(aVar.e);
                }
            } else if (aVar.d == CBImpressionTypeMoreApps) {
                if (this.a.getDelegate() != null) {
                    this.a.getDelegate().didCacheMoreApps();
                }
                if (Chartboost.c(this.a) != null) {
                    Chartboost.c(this.a, null);
                }
                Chartboost.c(this.a, aVar);
            }
            aVar.c = CBImpressionStateCached;
        }
    }

    @Override
    public void b(com.chartboost.sdk.impl.a aVar) {
        com.chartboost.sdk.a aVarA;
        com.chartboost.sdk.a aVarA2;
        Chartboost.d(this.a, null);
        if (aVar.d == CBImpressionTypeInterstitial) {
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didDismissInterstitial(aVar.e);
            }
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didCloseInterstitial(aVar.e);
            }
            if (aVar.c == CBImpressionStateDisplayedByDefaultController && (aVarA2 = Chartboost.a(this.a)) != null) {
                aVarA2.a(aVar, true);
                return;
            }
            return;
        }
        if (aVar.d == CBImpressionTypeMoreApps) {
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didDismissMoreApps();
            }
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didCloseMoreApps();
            }
            if (aVar.c == CBImpressionStateDisplayedByDefaultController && (aVarA = Chartboost.a(this.a)) != null) {
                aVarA.a(aVar, true);
            }
        }
    }

    private void a(JSONObject jSONObject, String str, k kVar) {
        if (jSONObject != null) {
            try {
                if (jSONObject.getString(str) != null) {
                    kVar.a(str, jSONObject.optString(str));
                }
            } catch (JSONException e) {
            }
        }
    }

    @Override
    public void a(com.chartboost.sdk.impl.a aVar, final String str, JSONObject jSONObject) {
        com.chartboost.sdk.a aVarA;
        com.chartboost.sdk.a aVarA2;
        Chartboost.d(this.a, null);
        boolean z = (str == null || str.equals("") || str.equals("null")) ? false : true;
        if (aVar.d == CBImpressionTypeInterstitial) {
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didDismissInterstitial(aVar.e);
            }
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didClickInterstitial(aVar.e);
            }
            if (aVar.c == CBImpressionStateDisplayedByDefaultController && (aVarA2 = Chartboost.a(this.a)) != null) {
                aVarA2.a(aVar, z ? false : true);
            }
        } else if (aVar.d == CBImpressionTypeMoreApps) {
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didDismissMoreApps();
            }
            if (this.a.getDelegate() != null) {
                this.a.getDelegate().didClickMoreApps();
            }
            if (aVar.c == CBImpressionStateDisplayedByDefaultController && (aVarA = Chartboost.a(this.a)) != null) {
                aVarA.a(aVar, z ? false : true);
            }
        }
        k kVar = new k("api", "click");
        kVar.a(Chartboost.d(this.a) == null ? this.a.b() : Chartboost.d(this.a));
        a(aVar.a, "to", kVar);
        a(aVar.a, "cgn", kVar);
        a(aVar.a, "creative", kVar);
        a(aVar.a, "ad_id", kVar);
        a(jSONObject, "cgn", kVar);
        a(jSONObject, "creative", kVar);
        a(jSONObject, "type", kVar);
        a(jSONObject, "more_type", kVar);
        kVar.c(this.a.getAppID(), this.a.getAppSignature());
        if (z) {
            kVar.h = new Chartboost$2$1(this, str);
            this.a.a(new com.chartboost.sdk.a$a(true, null));
        }
        Chartboost.e(this.a).a(kVar);
    }

    @Override
    public void c(com.chartboost.sdk.impl.a aVar) {
        Chartboost.a(this.a, aVar.d, aVar.d == CBImpressionTypeInterstitial ? aVar.e : null);
    }
}
