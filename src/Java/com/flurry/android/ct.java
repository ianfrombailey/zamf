package com.flurry.android;

import android.content.Context;

final class ct extends bk {
    private Context eO;
    private String eR;

    ct(FlurryAds flurryAds, Context context, String str) {
        this.eO = context;
        this.eR = str;
    }

    @Override
    public final void a() {
        FlurryAds.e(this.eO, this.eR);
    }
}
