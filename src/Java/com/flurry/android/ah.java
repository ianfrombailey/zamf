package com.flurry.android;

import android.util.Log;
import com.jumptap.adtag.JtAdView;
import com.jumptap.adtag.JtAdViewListener;
import java.util.Collections;

final class ah implements JtAdViewListener {
    private bo bz;

    ah(bo boVar) {
        this.bz = boVar;
    }

    public final void onNoAdFound(JtAdView jtAdView, int i) {
        this.bz.onRenderFailed(Collections.emptyMap());
        Log.d(bo.d(), "Jumptap Interstitial no ad found.");
    }

    public final void onNewAd(JtAdView jtAdView, int i, String str) {
        this.bz.onAdFilled(Collections.emptyMap());
        this.bz.onAdShown(Collections.emptyMap());
        Log.d(bo.d(), "Jumptap Interstitial new ad.");
    }

    public final void onInterstitialDismissed(JtAdView jtAdView, int i) {
        this.bz.onAdClosed(Collections.emptyMap());
        Log.d(bo.d(), "Jumptap Interstitial dismissed.");
    }

    public final void onFocusChange(JtAdView jtAdView, int i, boolean z) {
        Log.d(bo.d(), "Jumptap Interstitial focus changed.");
    }

    public final void onAdError(JtAdView jtAdView, int i, int i2) {
        Log.d(bo.d(), "Jumptap Interstitial error.");
    }
}
