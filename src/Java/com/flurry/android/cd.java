package com.flurry.android;

import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;

final class cd extends az {
    private static final String d = be.class.getSimpleName();

    cd() {
    }

    @Override
    protected final av b() {
        return new av("MMAdView", "4.6.0", "com.millennialmedia.android.MMAdView");
    }

    @Override
    protected final av c() {
        return new av("MMAdView", "4.6.0", "com.millennialmedia.android.MMAdView");
    }

    @Override
    protected final Bundle a(Context context) {
        Bundle bundleP = bp.p(context);
        if (TextUtils.isEmpty(bundleP.getString("com.flurry.millennial.MYAPID"))) {
            db.d(d, "The meta-data should include not empty value for com.flurry.millennial.MYAPID key in AndroidManifest.xml");
            return null;
        }
        return bundleP;
    }

    @Override
    protected final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adUnit == null || bundle == null) {
            return null;
        }
        return new ar(context, flurryAds, czVar, adUnit, bundle);
    }

    @Override
    protected final p a(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adCreative == null || bundle == null) {
            return null;
        }
        return new bi(context, flurryAds, czVar, adCreative, bundle);
    }
}
