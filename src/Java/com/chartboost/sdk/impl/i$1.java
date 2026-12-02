package com.chartboost.sdk.impl;

import android.content.Context;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.LinearLayout;
import org.json.JSONObject;

// anonymous class of i, written out because proguard renamed its fields.
class i$1 extends android.webkit.WebViewClient {
    final i a;

    i$1(i a) {
        this.a = a;
    }

    @Override
    public boolean shouldOverrideUrlLoading(WebView view, String url) {
        if (url == null) {
            return false;
        }
        if (url.contains("chartboost") && url.contains("click") && this.a.a != null) {
            this.a.a.onClick(this.a);
        }
        return true;
    }
}
