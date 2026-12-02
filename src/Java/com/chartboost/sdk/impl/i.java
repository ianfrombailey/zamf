package com.chartboost.sdk.impl;

import android.content.Context;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.LinearLayout;
import org.json.JSONObject;

public class i extends c implements h.b {
    private WebView b;

    public i(Context context) {
        super(context);
        this.b = new WebView(context);
        addView(this.b, new LinearLayout.LayoutParams(-1, -1));
        this.b.setBackgroundColor(0);
        this.b.setWebViewClient(new i$1(this));
    }

    @Override
    public void a(JSONObject jSONObject, int i) {
        String strOptString = jSONObject.optString("html");
        if (strOptString != null) {
            try {
                this.b.loadDataWithBaseURL("file:///android_res/", strOptString, "text/html", "UTF-8", null);
            } catch (Exception e) {
            }
        }
    }

    @Override
    public int a() {
        return com.chartboost.sdk.Libraries.d.a(100, getContext());
    }
}
