package com.flurry.android;

import android.graphics.Bitmap;
import android.webkit.WebView;
import android.webkit.WebViewClient;

final class c extends WebViewClient {
    private cl e;

    c(cl clVar) {
        this(clVar, (byte) 0);
    }

    private c(cl clVar, byte b) {
        this.e = clVar;
    }

    @Override
    public final boolean shouldOverrideUrlLoading(WebView webView, String str) {
        String str2 = "shouldOverrideUrlLoading: url = " + str;
        if (str == null || webView == null || webView != cl.a(this.e)) {
            return false;
        }
        boolean zA = cl.b(this.e) != null ? cl.b(this.e).a(str, cl.c(this.e)) : false;
        cl.a(this.e, false);
        return zA;
    }

    @Override
    public final void onPageStarted(WebView webView, String str, Bitmap bitmap) {
        String str2 = "onPageStarted: url = " + str;
        if (str != null && webView != null && webView == cl.a(this.e)) {
            if (cl.c(this.e)) {
                boolean zA = false;
                if (cl.b(this.e) != null) {
                    zA = cl.b(this.e).a(str, cl.c(this.e));
                }
                if (zA) {
                    webView.stopLoading();
                }
            }
            cl.a(this.e, true);
        }
    }

    @Override
    public final void onPageFinished(WebView webView, String str) {
        String str2 = "onPageFinished: url = " + str;
        if (str != null && webView != null && webView == cl.a(this.e)) {
            cl.a(this.e, false);
        }
    }
}
