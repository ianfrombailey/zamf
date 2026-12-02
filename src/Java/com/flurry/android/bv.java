package com.flurry.android;

import android.content.DialogInterface;

final class bv implements DialogInterface.OnDismissListener {
    private bn dW;

    bv(bn bnVar) {
        this.dW = bnVar;
    }

    @Override
    public final void onDismiss(DialogInterface dialogInterface) {
        if (bn.b(this.dW) != null) {
            bn.b(this.dW).loadUrl("javascript:if(window.mraid){window.mraid.close();};");
        }
    }
}
