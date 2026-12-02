package com.flurry.android;

import android.content.DialogInterface;
import java.util.HashMap;

final class bt implements DialogInterface.OnClickListener {
    private cw dU;
    private int dV;
    private bn dW;

    bt(bn bnVar, cw cwVar, int i) {
        this.dW = bnVar;
        this.dU = cwVar;
        this.dV = i;
    }

    @Override
    public final void onClick(DialogInterface dialogInterface, int i) {
        HashMap map = new HashMap();
        map.put("sourceEvent", this.dU.eW);
        this.dW.a("userCanceled", map, this.dW.M, this.dW.L, this.dW.N, this.dV + 1);
        dialogInterface.dismiss();
        if (bn.s(this.dW) != null && this.dW.ad() == 3) {
            bn.s(this.dW).start();
        }
    }
}
