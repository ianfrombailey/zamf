package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;

abstract class ck {
    public abstract ViewGroup.LayoutParams a(Context context, AdSpaceLayout adSpaceLayout);

    ck() {
        this((byte) 0);
    }

    private ck(byte b) {
    }

    public final int b(Context context, AdSpaceLayout adSpaceLayout) {
        if (adSpaceLayout.getAdWidth().intValue() != 0) {
            return bd.b(context, adSpaceLayout.getAdWidth().intValue());
        }
        return -1;
    }

    public final int c(Context context, AdSpaceLayout adSpaceLayout) {
        return adSpaceLayout.getAdHeight().intValue() != 0 ? bd.b(context, adSpaceLayout.getAdHeight().intValue()) : l();
    }

    public int l() {
        return -2;
    }
}
