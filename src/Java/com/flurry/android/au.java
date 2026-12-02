package com.flurry.android;

import android.util.Log;
import com.mobclix.android.sdk.MobclixFullScreenAdView;
import com.mobclix.android.sdk.MobclixFullScreenAdViewListener;
import java.util.Collections;

final class au implements MobclixFullScreenAdViewListener {
    private cg bQ;

    au(cg cgVar) {
        this.bQ = cgVar;
    }

    public final void onDismissAd(MobclixFullScreenAdView mobclixFullScreenAdView) {
        this.bQ.onAdClosed(Collections.emptyMap());
        Log.d(cg.d(), "Mobclix Interstitial ad dismissed.");
    }

    public final void onFailedLoad(MobclixFullScreenAdView mobclixFullScreenAdView, int i) {
        this.bQ.onRenderFailed(Collections.emptyMap());
        Log.d(cg.d(), "Mobclix Interstitial ad failed to load.");
    }

    public final void onFinishLoad(MobclixFullScreenAdView mobclixFullScreenAdView) {
        this.bQ.onAdFilled(Collections.emptyMap());
        Log.d(cg.d(), "Mobclix Interstitial ad successfully loaded.");
    }

    public final void onPresentAd(MobclixFullScreenAdView mobclixFullScreenAdView) {
        this.bQ.onAdShown(Collections.emptyMap());
        Log.d(cg.d(), "Mobclix Interstitial ad successfully shown.");
    }

    public final String keywords() {
        Log.d(cg.d(), "Mobclix keyword callback.");
        return null;
    }

    public final String query() {
        Log.d(cg.d(), "Mobclix query callback.");
        return null;
    }
}
