package com.flurry.android;

import android.content.Context;

final class cp extends bk {
    private Context eO;
    private String eP;
    private ac eQ;
    private FlurryAds ee;

    cp(FlurryAds flurryAds, Context context, String str, ac acVar) {
        this.ee = flurryAds;
        this.eO = context;
        this.eP = str;
        this.eQ = acVar;
    }

    @Override
    public final void a() {
        this.ee.a(this.eO, this.eP, this.eQ.h());
    }
}
