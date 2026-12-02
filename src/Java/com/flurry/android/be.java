package com.flurry.android;

import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;

final class be extends az {
    private static final String d = be.class.getSimpleName();

    be() {
    }

    @Override
    protected final av b() {
        return new av("JTAdTag", "1.1.10.4", "com.jumptap.adtag.JtAdInterstitial");
    }

    @Override
    protected final av c() {
        return new av("JTAdTag", "1.1.10.4", "com.jumptap.adtag.JtAdView");
    }

    @Override
    protected final Bundle a(Context context) {
        Bundle bundleP = bp.p(context);
        if (TextUtils.isEmpty(bundleP.getString("com.flurry.jumptap.PUBLISHER_ID"))) {
            db.d(d, "The meta-data should include not empty value for com.flurry.jumptap.PUBLISHER_ID key in AndroidManifest.xml");
            return null;
        }
        return bundleP;
    }

    @Override
    protected final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adUnit == null || bundle == null) {
            return null;
        }
        return new bo(context, flurryAds, czVar, adUnit, bundle);
    }

    @Override
    protected final p a(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adCreative == null || bundle == null) {
            return null;
        }
        return new e(context, flurryAds, czVar, adCreative, bundle);
    }
}
