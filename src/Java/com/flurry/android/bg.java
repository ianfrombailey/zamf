package com.flurry.android;

import android.util.Log;
import com.millennialmedia.android.MMAdView;
import java.util.Collections;

final class bg implements MMAdView.MMAdListener {
    private bi dg;

    bg(bi biVar) {
        this.dg = biVar;
    }

    public final void MMAdFailed(MMAdView mMAdView) {
        this.dg.onRenderFailed(Collections.emptyMap());
        Log.d(bi.d(), "Millennial MMAdView failed to load ad.");
    }

    public final void MMAdReturned(MMAdView mMAdView) {
        this.dg.onAdFilled(Collections.emptyMap());
        this.dg.onAdShown(Collections.emptyMap());
        Log.d(bi.d(), "Millennial MMAdView returned ad." + System.currentTimeMillis());
    }

    public final void MMAdClickedToOverlay(MMAdView mMAdView) {
        this.dg.onAdClicked(Collections.emptyMap());
        Log.d(bi.d(), "Millennial MMAdView clicked to overlay.");
    }

    public final void MMAdOverlayLaunched(MMAdView mMAdView) {
        Log.d(bi.d(), "Millennial MMAdView banner overlay launched.");
    }

    public final void MMAdRequestIsCaching(MMAdView mMAdView) {
        Log.d(bi.d(), "Millennial MMAdView banner request is caching.");
    }

    public final void MMAdCachingCompleted(MMAdView mMAdView, boolean z) {
        Log.d(bi.d(), "Millennial MMAdView banner caching completed.");
    }
}
