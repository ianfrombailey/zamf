package com.flurry.android;

import android.util.Log;
import com.millennialmedia.android.MMAdView;
import java.util.Collections;

final class cc implements MMAdView.MMAdListener {
    private ar ep;

    cc(ar arVar) {
        this.ep = arVar;
    }

    public final void MMAdFailed(MMAdView mMAdView) {
        this.ep.onRenderFailed(Collections.emptyMap());
        Log.d(ar.d(), "Millennial MMAdView Interstitial failed to load ad.");
    }

    public final void MMAdReturned(MMAdView mMAdView) {
        Log.d(ar.d(), "Millennial MMAdView In returned interstitial ad.");
    }

    public final void MMAdClickedToOverlay(MMAdView mMAdView) {
        this.ep.onAdClicked(Collections.emptyMap());
        Log.d(ar.d(), "Millennial MMAdView Interstitial clicked to overlay." + System.currentTimeMillis());
    }

    public final void MMAdOverlayLaunched(MMAdView mMAdView) {
        this.ep.onAdFilled(Collections.emptyMap());
        this.ep.onAdShown(Collections.emptyMap());
        this.ep.onAdClosed(Collections.emptyMap());
        Log.d(ar.d(), "Millennial MMAdView Interstitial overlay launched." + System.currentTimeMillis());
    }

    public final void MMAdRequestIsCaching(MMAdView mMAdView) {
        Log.d(ar.d(), "Millennial MMAdView Interstitial request is caching.");
    }

    public final void MMAdCachingCompleted(MMAdView mMAdView, boolean z) {
        Log.d(ar.d(), "Millennial MMAdView Interstitial caching completed." + System.currentTimeMillis() + " fInter_success = " + ar.a(this.ep) + " success = " + z);
        if (!ar.a(this.ep)) {
            mMAdView.display();
        }
    }
}
