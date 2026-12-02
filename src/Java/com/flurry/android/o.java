package com.flurry.android;

import android.content.DialogInterface;

final class o implements DialogInterface.OnDismissListener {
    private cs I;

    o(cs csVar) {
        this.I = csVar;
    }

    @Override
    public final void onDismiss(DialogInterface dialogInterface) {
        if (bn.l(this.I.dW) != null && bn.m(this.I.dW) != null) {
            bn.m(this.I.dW).onHideCustomView();
        }
    }
}
