package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;

final class cr extends bk {
    private Context eO;
    private FlurryAds ee;

    cr(FlurryAds flurryAds, Context context) {
        this.ee = flurryAds;
        this.eO = context;
    }

    @Override
    public final void a() {
        this.ee.e(this.ee.a(this.eO, "", (ViewGroup) null, true, FlurryAdSize.BANNER_BOTTOM));
    }
}
