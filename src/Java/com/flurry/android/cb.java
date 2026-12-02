package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;

final class cb extends bf {
    private final ao eo;

    public cb(ao aoVar, AdUnit adUnit) {
        super(adUnit);
        this.eo = aoVar;
    }

    @Override
    public final void a(Context context, ViewGroup viewGroup) {
        if (this.eo != null) {
            this.eo.f();
        }
    }
}
