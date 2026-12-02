package com.flurry.android;

import android.util.Log;
import com.jumptap.adtag.JtAdView;
import com.jumptap.adtag.JtAdViewListener;
import java.util.Collections;

final class aa implements JtAdViewListener {
    private e ad;

    aa(e eVar) {
        this.ad = eVar;
    }

    public final void onNoAdFound(JtAdView jtAdView, int i) {
        this.ad.onRenderFailed(Collections.emptyMap());
        Log.d(e.d(), "Jumptap AdView no ad found.");
    }

    public final void onNewAd(JtAdView jtAdView, int i, String str) {
        this.ad.onAdFilled(Collections.emptyMap());
        this.ad.onAdShown(Collections.emptyMap());
        Log.d(e.d(), "Jumptap AdView new ad.");
    }

    public final void onInterstitialDismissed(JtAdView jtAdView, int i) {
        this.ad.onAdClosed(Collections.emptyMap());
        Log.d(e.d(), "Jumptap AdView dismissed.");
    }

    public final void onFocusChange(JtAdView jtAdView, int i, boolean z) {
        Log.d(e.d(), "Jumptap AdView focus changed.");
    }

    public final void onAdError(JtAdView jtAdView, int i, int i2) {
        Log.d(e.d(), "Jumptap AdView error.");
        this.ad.onRenderFailed(Collections.emptyMap());
    }
}
