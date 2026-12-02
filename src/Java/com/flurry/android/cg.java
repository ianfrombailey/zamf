package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import com.mobclix.android.sdk.MobclixFullScreenAdView;

final class cg extends m {
    private static final String d = cg.class.getSimpleName();

    static String d() {
        return d;
    }

    public cg(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        super(context, flurryAds, czVar, adUnit);
    }

    @Override
    public final void f() {
        MobclixFullScreenAdView mobclixFullScreenAdView = new MobclixFullScreenAdView((Activity) getContext());
        mobclixFullScreenAdView.addMobclixAdViewListener(new au(this));
        mobclixFullScreenAdView.requestAndDisplayAd();
    }
}
