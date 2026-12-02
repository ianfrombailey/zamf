package com.chartboost.sdk.impl;

import static com.chartboost.sdk.impl.a.c.CBImpressionTypeInterstitial;
import static com.chartboost.sdk.impl.a.c.CBImpressionTypeMoreApps;
import android.content.Intent;
import android.net.Uri;
import com.chartboost.sdk.Chartboost;
import java.util.Date;
import org.json.JSONObject;

public class a {
    public JSONObject a;
    public Date b;
    public b c;
    public c d;
    public String e;
    public com.chartboost.sdk.b f;
    public a$a g;
    public s h;
    public boolean i;
    public boolean j;
    public boolean k;

    public enum b {
        CBImpressionStateOther,
        CBImpressionStateWaitingForDisplay,
        CBImpressionStateDisplayedByDefaultController,
        CBImpressionStateWaitingForDismissal,
        CBImpressionStateWaitingForCaching,
        CBImpressionStateCached;
    }

    public enum c {
        CBImpressionTypeOther,
        CBImpressionTypeInterstitial,
        CBImpressionTypeMoreApps;
    }

    public a(JSONObject jSONObject, c cVar, a$a interfaceC0004a, b bVar, String str) {
        jSONObject = jSONObject == null ? new JSONObject() : jSONObject;
        this.c = bVar;
        this.e = str;
        this.a = jSONObject;
        this.b = new Date();
        this.g = interfaceC0004a;
        this.d = cVar;
        this.i = false;
        this.j = false;
        this.k = false;
        boolean zEquals = jSONObject.optString("type", "").equals("native");
        if (zEquals && this.d == CBImpressionTypeInterstitial) {
            this.f = new com.chartboost.sdk.impl.b(this);
        } else if (zEquals && this.d == CBImpressionTypeMoreApps) {
            this.f = new h(this);
        } else {
            this.f = new v(this);
        }
        this.f.c = new a$1(this, this);
        this.f.a = new a$2(this, this);
        this.f.b = new a$3(this, this);
        this.f.d = new a$4(this, this);
        this.f.a(jSONObject);
    }

    public boolean a() {
        this.i = true;
        this.j = true;
        this.k = true;
        this.f.a();
        if (this.f.d() != null) {
            return true;
        }
        this.i = false;
        this.j = false;
        this.k = false;
        return false;
    }

    public void b() {
        if (this.h != null) {
            this.h.a();
            try {
                if (this.f.d().getParent() != null) {
                    this.h.removeView(this.f.d());
                }
            } catch (Exception e) {
            }
        }
        if (this.f != null) {
            this.f.c();
        }
        this.a = null;
        this.b = null;
        this.g = null;
        this.f = null;
        this.h = null;
    }

    public void c() {
        if (this.h != null) {
            this.h.a();
            try {
                if (this.f.d().getParent() != null) {
                    this.h.removeView(this.f.d());
                }
            } catch (Exception e) {
            }
        }
        if (this.f != null) {
            this.f.e();
        }
    }
}
