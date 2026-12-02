package com.chartboost.sdk.impl;

import android.app.Activity;
import android.content.Context;
import android.graphics.Rect;
import android.os.Build;
import android.util.Log;
import android.view.Display;
import android.view.WindowManager;
import com.chartboost.sdk.Chartboost;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import org.json.JSONException;
import org.json.JSONObject;

public class k {
    public String a;
    public String b;
    public Map<String, String> d;
    public JSONObject e;
    public Map<String, String> f;
    public List<String> g;
    public a h;
    public boolean i;
    public JSONObject j = null;
    public String c = "GET";

    public interface a {
        void a(JSONObject jSONObject);
    }

    public k(String str, String str2) {
        this.a = str;
        this.b = str2;
    }

    public void a(String str, String str2) {
        if (this.e == null) {
            this.e = new JSONObject();
            this.c = "POST";
        }
        try {
            this.e.put(str, str2);
        } catch (JSONException e) {
            e.printStackTrace();
        }
    }

    public void b(String str, String str2) {
        if (this.d == null) {
            this.d = new HashMap();
        }
        this.d.put(str, str2);
    }

    private void b(Context context) {
        int width = 0;
        int height = 0;
        // the visible frame; the display size fills in what it can't give
        try {
            if (context instanceof Activity) {
                Rect rect = new Rect();
                ((Activity) context).getWindow().getDecorView().getWindowVisibleDisplayFrame(rect);
                if (Build.VERSION.SDK_INT < 9) {
                    rect.top = 0;
                }
                width = rect.width();
                height = rect.height();
            }
        } catch (Exception e2) {
        }
        Display defaultDisplay = ((WindowManager) context.getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay();
        if (width <= 0) {
            width = defaultDisplay.getWidth();
        }
        if (height <= 0) {
            height = defaultDisplay.getHeight();
        }
        a("w", new StringBuilder().append(width).toString());
        a("h", new StringBuilder().append(height).toString());
    }

    public void a(Context context) {
        a("app", Chartboost.sharedChartboost().getAppID());
        if (Build.PRODUCT.equals("sdk")) {
            a("model", "Android Simulator");
            a("identity", com.chartboost.sdk.Libraries.d.b());
        } else {
            a("model", Build.MODEL);
            a("identity", com.chartboost.sdk.Libraries.d.b());
        }
        a("device_type", String.valueOf(Build.MANUFACTURER) + " " + Build.MODEL);
        a("os", "Android " + Build.VERSION.RELEASE);
        a("country", Locale.getDefault().getCountry());
        a("language", Locale.getDefault().getLanguage());
        a("sdk", "3.1.5");
        a("timestamp", new StringBuilder(String.valueOf(new Date().getTime())).toString());
        b(context);
        a("scale", new StringBuilder().append(context.getResources().getDisplayMetrics().density).toString());
        try {
            a("bundle", context.getPackageManager().getPackageInfo(context.getPackageName(), 128).versionName);
        } catch (Exception e) {
        }
    }

    public void c(String str, String str2) {
        String strB = com.chartboost.sdk.Libraries.b.b(com.chartboost.sdk.Libraries.b.a((String.valueOf(this.c) + " " + a() + "\n" + str2 + "\n" + b()).getBytes()));
        b("X-Chartboost-App", str);
        b("X-Chartboost-Signature", strB);
    }

    public String a() {
        return "/" + this.a + "/" + this.b + com.chartboost.sdk.Libraries.d.a(this.f);
    }

    public String b() {
        return this.e.toString();
    }

    public Map<String, String> c() {
        return this.d;
    }

    public static k a(JSONObject jSONObject) {
        try {
            k kVar = new k(jSONObject.getString("controller"), jSONObject.getString("action"));
            kVar.g = com.chartboost.sdk.Libraries.d.a(jSONObject.optJSONArray("params"));
            kVar.f = com.chartboost.sdk.Libraries.d.a(jSONObject.optJSONObject("query"));
            kVar.e = jSONObject.optJSONObject("body");
            kVar.i = jSONObject.getBoolean("ensureDelivery");
            kVar.d = com.chartboost.sdk.Libraries.d.a(jSONObject.optJSONObject("headers"));
            return kVar;
        } catch (Exception e) {
            Log.w("Chartboost", "Unable to deserialize failed request");
            return null;
        }
    }

    public JSONObject d() {
        try {
            JSONObject jSONObject = new JSONObject();
            jSONObject.put("controller", this.a);
            jSONObject.put("action", this.b);
            jSONObject.put("params", com.chartboost.sdk.Libraries.d.a(this.g));
            jSONObject.put("query", com.chartboost.sdk.Libraries.d.b(this.f));
            jSONObject.put("body", this.e);
            jSONObject.put("ensureDelivery", this.i);
            jSONObject.put("headers", com.chartboost.sdk.Libraries.d.b(this.d));
            return jSONObject;
        } catch (Exception e) {
            Log.w("Chartboost", "Unable to serialize failed request");
            return null;
        }
    }
}
