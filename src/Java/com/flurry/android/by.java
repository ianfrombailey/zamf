package com.flurry.android;

import android.webkit.WebChromeClient;

final class by implements BasicWebView$BasicWebViewFullScreenTransitionHandler$BasicWebViewFullScreenTransitionCallback {
    private WebChromeClient.CustomViewCallback em;

    public by(WebChromeClient.CustomViewCallback customViewCallback) {
        this.em = customViewCallback;
    }

    @Override
    public final void onBasicWebViewTransitionFromFullScreenFinished() {
        if (this.em != null) {
            this.em.onCustomViewHidden();
        }
    }
}
