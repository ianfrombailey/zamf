package com.flurry.android;

import android.content.DialogInterface;

final class q implements DialogInterface.OnShowListener {
    private cs I;

    q(cs csVar) {
        this.I = csVar;
    }

    @Override
    public final void onShow(DialogInterface dialogInterface) {
        if (bn.p(this.I.dW) != null) {
            bn.p(this.I.dW).hide();
        }
    }
}
