package com.flurry.android;

import android.content.Context;
import android.content.Intent;

final class aq extends ao {
    public aq(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        super(context, flurryAds, czVar, adUnit);
    }

    @Override
    public final void f() {
        if (!C().a(getContext(), new Intent(getContext(), FlurryFullscreenTakeoverActivity.class), E().getAdSpace().toString())) {
            db.d(d, "Unable to launch FlurryFullscreenTakeoverActivity. Fix by declaring this Activity in your AndroidManifest.xml");
        }
    }
}
