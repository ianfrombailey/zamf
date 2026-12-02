package com.chartboost.sdk;

import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDisplay;
import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.util.DisplayMetrics;
import android.view.MotionEvent;
import android.view.View;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Libraries.e;
import com.chartboost.sdk.impl.s;
import org.json.JSONObject;

public abstract class b {
    protected JSONObject f;
    protected com.chartboost.sdk.impl.a g;
    private int h;
    private int i;
    private int j;
    public a a = null;
    public c b = null;
    public a c = null;
    public a d = null;
    protected int e = 0;
    private b$b k = null;

    public interface a {
        void a();
    }

    public interface c {
        void a(String str, JSONObject jSONObject);
    }

    protected abstract b$b a(Context context);

    public b(com.chartboost.sdk.impl.a aVar) {
        this.g = aVar;
    }

    public void a(JSONObject jSONObject) {
        this.i = 0;
        this.j = 0;
        this.h = 0;
        this.f = jSONObject.optJSONObject("assets");
        if (this.f != null || this.d == null) {
            return;
        }
        this.d.a();
    }

    protected void a(String str, e.b bVar) {
        a(str, bVar, false);
    }

    protected void a(String str, e.b bVar, boolean z) {
        Bundle bundle = new Bundle();
        bundle.putBoolean("paramNoMemoryCache", z);
        a(this.f, str, bVar, bundle);
    }

    protected void a(JSONObject jSONObject, String str, e.b bVar, Bundle bundle) {
        JSONObject jSONObjectOptJSONObject = jSONObject.optJSONObject(str);
        if (jSONObjectOptJSONObject != null) {
            this.j++;
            com.chartboost.sdk.Libraries.e.a().a(jSONObjectOptJSONObject.optString("url"), jSONObjectOptJSONObject.optString("checksum"), bVar, null, bundle);
            return;
        }
        a((com.chartboost.sdk.Libraries.a$a) null);
    }

    protected void a(com.chartboost.sdk.Libraries.a$a c0000a) {
        if (c0000a != null) {
            this.h++;
        }
        this.i++;
        if (this.i != this.e || a() || this.d == null) {
            return;
        }
        this.d.a();
    }

    public boolean a() {
        if (this.h != this.j) {
            return false;
        }
        if (this.c != null) {
            this.c.a();
        }
        return true;
    }

    public boolean b() {
        if (this.g.c != CBImpressionStateWaitingForDisplay) {
            return false;
        }
        Chartboost.sharedChartboost().a(this.g);
        Activity activityB = Chartboost.sharedChartboost().b();
        if (activityB == null) {
            this.k = null;
            return false;
        }
        this.k = a(activityB);
        if (this.k.a(activityB)) {
            return true;
        }
        this.k = null;
        return false;
    }

    public void c() {
        e();
        this.c = null;
        this.d = null;
        this.b = null;
        this.a = null;
        this.f = null;
    }

    public b$b d() {
        return this.k;
    }

    public void e() {
        if (this.k != null) {
            this.k.b();
        }
        this.k = null;
    }
}
