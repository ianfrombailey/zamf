package com.flurry.android;

import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;

final class al extends az {
    private static final String d = be.class.getSimpleName();

    al() {
    }

    @Override
    protected final av b() {
        return new av("mobclix", "3.2.0", "com.mobclix.android.sdk.MobclixFullScreenAdView");
    }

    @Override
    protected final av c() {
        return new av("mobclix", "3.2.0", "com.mobclix.android.sdk.MobclixAdView");
    }

    @Override
    protected final Bundle a(Context context) {
        Bundle bundleP = bp.p(context);
        if (TextUtils.isEmpty(bundleP.getString("com.mobclix.APPLICATION_ID"))) {
            db.d(d, "The meta-data should include not empty value for com.mobclix.APPLICATION_ID key in AndroidManifest.xml");
            return null;
        }
        return bundleP;
    }

    @Override
    protected final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adUnit == null || bundle == null) {
            return null;
        }
        return new cg(context, flurryAds, czVar, adUnit);
    }

    @Override
    protected final p a(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle) {
        if (context == null || flurryAds == null || czVar == null || adCreative == null || bundle == null) {
            return null;
        }
        return new aw(context, flurryAds, czVar, adCreative);
    }
}
