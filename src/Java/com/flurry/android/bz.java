package com.flurry.android;

import android.content.Intent;
import android.graphics.Bitmap;
import android.net.Uri;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.util.Collections;
import java.util.Map;

final class bz extends WebViewClient {
    private bn dW;

    bz(bn bnVar) {
        this(bnVar, (byte) 0);
    }

    private bz(bn bnVar, byte b) {
        this.dW = bnVar;
    }

    @Override
    public final void onLoadResource(WebView webView, String str) {
        String lastPathSegment;
        String str2 = "onLoadResource: url = " + str;
        super.onLoadResource(webView, str);
        if (str != null && webView != null && webView == bn.b(this.dW)) {
            if (!str.equalsIgnoreCase(bn.b(this.dW).getUrl())) {
                bn.c(this.dW);
            }
            if (!bn.d(this.dW) && (lastPathSegment = Uri.parse(str).getLastPathSegment()) != null && lastPathSegment.equalsIgnoreCase("mraid.js")) {
                bn.a(this.dW, true);
                if (bn.e(this.dW)) {
                    bn.f(this.dW);
                }
            }
        }
    }

    @Override
    public final void onPageStarted(WebView webView, String str, Bitmap bitmap) {
        String str2 = "onPageStarted: url = " + str;
        if (str != null && webView != null && webView == bn.b(this.dW)) {
            bn.g(this.dW);
            bn.b(this.dW, false);
            bn.a(this.dW, false);
        }
    }

    @Override
    public final void onPageFinished(WebView webView, String str) {
        String str2 = "onPageFinished: url = " + str;
        if (str != null && webView != null && webView == bn.b(this.dW)) {
            bn.c(this.dW);
            bn.h(this.dW);
            if (!this.dW.a(bn.b(this.dW)) && (this.dW.ad() == 2 || this.dW.ad() == 1)) {
                this.dW.addView(bn.b(this.dW));
            }
            bn.b(this.dW, true);
            if (bn.d(this.dW)) {
                bn.f(this.dW);
            }
        }
    }

    @Override
    public final boolean shouldOverrideUrlLoading(WebView webView, String str) {
        String str2 = "shouldOverrideUrlLoading: url = " + str;
        if (str == null || webView == null || webView != bn.b(this.dW)) {
            return false;
        }
        Uri uri = Uri.parse(str);
        if (uri.getScheme() != null && uri.getScheme().equals("flurry")) {
            String queryParameter = uri.getQueryParameter("event");
            if (queryParameter != null) {
                bn.i(this.dW).add(queryParameter);
                Map<String, String> mapT = bd.t(uri.getEncodedQuery());
                if (mapT.containsKey("guid")) {
                    AdUnit adUnitA = bn.a(this.dW, mapT.get("guid"));
                    cz czVarB = bn.b(this.dW, mapT.get("guid"));
                    if (adUnitA != null && czVarB != null) {
                        this.dW.a(queryParameter, mapT, adUnitA, czVarB, 0, 0);
                    }
                } else {
                    this.dW.a(queryParameter, mapT, this.dW.M, this.dW.L, this.dW.N, 0);
                }
            }
            return true;
        }
        this.dW.a("clicked", Collections.emptyMap());
        if (this.dW.ag()) {
            return false;
        }
        String string = this.dW.M.getAdSpace().toString();
        Intent intent = new Intent(bn.j(this.dW), FlurryFullscreenTakeoverActivity.class);
        intent.putExtra("url", str);
        if (!this.dW.K.a(bn.j(this.dW), intent, string)) {
            db.d(bn.a(this.dW), "Unable to launch FlurryFullscreenTakeoverActivity, falling back to browser. Fix by declaring this Activity in your AndroidManifest.xml");
            this.dW.K.b(bn.j(this.dW), str, string);
        }
        return true;
    }

    @Override
    public final void onReceivedError(WebView webView, int i, String str, String str2) {
        this.dW.a("renderFailed", Collections.emptyMap(), this.dW.M, this.dW.L, this.dW.N, 0);
    }
}
