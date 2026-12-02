package com.flurry.android;

import android.view.View;
import android.webkit.WebChromeClient;

final class am extends WebChromeClient {
    private cl e;

    am(cl clVar) {
        this(clVar, (byte) 0);
    }

    private am(cl clVar, byte b) {
        this.e = clVar;
    }

    @Override
    public final void onShowCustomView(View view, WebChromeClient.CustomViewCallback customViewCallback) {
        cl.b(this.e, true);
        if (cl.d(this.e) != null) {
            bh bhVarD = cl.d(this.e);
            bhVarD.a(this.e, view, bhVarD.h.getRequestedOrientation(), new by(customViewCallback));
        }
    }

    @Override
    public final void onShowCustomView(View view, int i, WebChromeClient.CustomViewCallback customViewCallback) {
        cl.b(this.e, true);
        if (cl.d(this.e) != null) {
            cl.d(this.e).a(this.e, view, i, new by(customViewCallback));
        }
    }

    @Override
    public final void onHideCustomView() {
        if (cl.d(this.e) != null) {
            cl.d(this.e).Z();
        }
        cl.b(this.e, false);
    }
}
