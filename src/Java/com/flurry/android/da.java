package com.flurry.android;

import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;

class da extends az {
    private static final String d = da.class.getSimpleName();

    da() {
    }

    @Override
    protected final av b() {
        return new av("GoogleAdMobAdsSdk", "6.2.1", "com.google.ads.InterstitialAd");
    }

    @Override
    protected final av c() {
        return new av("GoogleAdMobAdsSdk", "6.2.1", "com.google.ads.AdView");
    }

    @Override
    protected final Bundle a(Context context) {
        Bundle bundleP = bp.p(context);
        if (TextUtils.isEmpty(bundleP.getString("com.flurry.admob.MY_AD_UNIT_ID"))) {
            db.d(d, "The meta-data should include not empty value for com.flurry.admob.MY_AD_UNIT_ID key in AndroidManifest.xml");
            return null;
        }
        return bundleP;
    }

    @Override
    protected final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adUnit == null || bundle == null) {
            return null;
        }
        return new ak(context, flurryAds, czVar, adUnit, bundle);
    }

    @Override
    protected final p a(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adCreative == null || bundle == null) {
            return null;
        }
        return new ai(context, flurryAds, czVar, adCreative, bundle);
    }
}
