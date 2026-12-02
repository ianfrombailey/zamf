package com.flurry.android;

import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;

final class b extends az {
    private static final String d = b.class.getSimpleName();

    b() {
    }

    @Override
    protected final av b() {
        return new av("InMobiAndroidSDK", "3.5.0", "com.inmobi.androidsdk.IMAdInterstitial");
    }

    @Override
    protected final av c() {
        return new av("InMobiAndroidSDK", "3.5.0", "com.inmobi.androidsdk.IMAdView");
    }

    @Override
    protected final Bundle a(Context context) {
        Bundle bundleP = bp.p(context);
        if (TextUtils.isEmpty(bundleP.getString("com.flurry.inmobi.MY_APP_ID"))) {
            db.d(d, "The meta-data should include not empty value for com.flurry.inmobi.MY_APP_ID key in AndroidManifest.xml");
            return null;
        }
        return bundleP;
    }

    @Override
    protected final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adUnit == null || bundle == null) {
            return null;
        }
        return new u(context, flurryAds, czVar, adUnit, bundle);
    }

    @Override
    protected final p a(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adCreative == null || bundle == null) {
            return null;
        }
        return new an(context, flurryAds, czVar, adCreative, bundle);
    }
}
