package com.flurry.android;

import android.content.Context;
import java.util.Map;

final class cw {
    final Context J;
    final cz L;
    final AdUnit M;
    final Map<String, String> bv;
    final String eW;
    final int eX;

    cw(String str, Map<String, String> map, Context context, AdUnit adUnit, cz czVar, int i) {
        this.eW = str;
        this.bv = map;
        this.J = context;
        this.M = adUnit;
        this.L = czVar;
        this.eX = i;
    }

    public final String toString() {
        StringBuilder sb = new StringBuilder();
        sb.append("event=").append(this.eW);
        sb.append(",params=").append(this.bv);
        sb.append(",adspace=").append(this.M.getAdSpace());
        return sb.toString();
    }
}
