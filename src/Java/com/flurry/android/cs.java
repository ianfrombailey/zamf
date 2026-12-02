package com.flurry.android;

import android.app.Dialog;
import android.view.View;
import android.view.ViewGroup;
import android.webkit.WebChromeClient;
import android.widget.FrameLayout;

final class cs extends WebChromeClient {
    final bn dW;

    cs(bn bnVar) {
        this(bnVar, (byte) 0);
    }

    private cs(bn bnVar, byte b) {
        this.dW = bnVar;
    }

    @Override
    public final void onShowCustomView(View view, WebChromeClient.CustomViewCallback customViewCallback) {
        if (bn.k(this.dW) != null) {
            onShowCustomView(view, bn.k(this.dW).getRequestedOrientation(), customViewCallback);
        }
    }

    @Override
    public final void onShowCustomView(View view, int i, WebChromeClient.CustomViewCallback customViewCallback) {
        if (bn.k(this.dW) != null) {
            if (bn.l(this.dW) != null && bn.m(this.dW) != null) {
                bn.m(this.dW).onHideCustomView();
                return;
            }
            bn.a(this.dW, view);
            bn.a(this.dW, bn.k(this.dW).getRequestedOrientation());
            bn.a(this.dW, customViewCallback);
            bn.a(this.dW, new FrameLayout(bn.j(this.dW)));
            bn.n(this.dW).setBackgroundColor(-16777216);
            bn.n(this.dW).addView(bn.l(this.dW), new FrameLayout.LayoutParams(-1, -1, 17));
            ((ViewGroup) bn.k(this.dW).getWindow().getDecorView()).addView(bn.n(this.dW), -1, -1);
            if (bn.o(this.dW) == null) {
                bn.a(this.dW, new r(this, bn.j(this.dW), 16973841));
                bn.o(this.dW).getWindow().setType(1000);
                bn.o(this.dW).setOnShowListener(new q(this));
                bn.o(this.dW).setOnDismissListener(new o(this));
                bn.o(this.dW).setCancelable(true);
                bn.o(this.dW).show();
            }
            ax.a(bn.k(this.dW), i, true);
            this.dW.K.b(this.dW.M.getAdSpace().toString(), false);
        }
    }

    @Override
    public final void onHideCustomView() {
        if (bn.k(this.dW) != null && bn.l(this.dW) != null) {
            if (bn.p(this.dW) != null) {
                bn.p(this.dW).show();
            }
            ((ViewGroup) bn.k(this.dW).getWindow().getDecorView()).removeView(bn.n(this.dW));
            bn.n(this.dW).removeView(bn.l(this.dW));
            if (bn.o(this.dW) != null && bn.o(this.dW).isShowing()) {
                bn.o(this.dW).hide();
                bn.o(this.dW).setOnDismissListener(null);
                bn.o(this.dW).dismiss();
            }
            bn.a(this.dW, (Dialog) null);
            ax.a(bn.k(this.dW), bn.q(this.dW));
            bn.r(this.dW).onCustomViewHidden();
            bn.a(this.dW, (WebChromeClient.CustomViewCallback) null);
            bn.a(this.dW, (FrameLayout) null);
            bn.a(this.dW, (View) null);
            this.dW.K.j(this.dW.M.getAdSpace().toString());
        }
    }
}
