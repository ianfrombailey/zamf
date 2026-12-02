package com.flurry.android;

import android.util.Log;
import com.mobclix.android.sdk.MobclixAdView;
import com.mobclix.android.sdk.MobclixAdViewListener;
import java.util.Collections;

final class bj implements MobclixAdViewListener {
    private aw dn;

    bj(aw awVar) {
        this.dn = awVar;
    }

    public final void onSuccessfulLoad(MobclixAdView mobclixAdView) {
        this.dn.onAdFilled(Collections.emptyMap());
        this.dn.onAdShown(Collections.emptyMap());
        Log.d(aw.d(), "Mobclix AdView ad successfully loaded.");
    }

    public final void onFailedLoad(MobclixAdView mobclixAdView, int i) {
        this.dn.onRenderFailed(Collections.emptyMap());
        Log.d(aw.d(), "Mobclix AdView ad failed to load.");
    }

    public final boolean onOpenAllocationLoad(MobclixAdView mobclixAdView, int i) {
        Log.d(aw.d(), "Mobclix AdView loaded an open allocation ad.");
        return true;
    }

    public final void onAdClick(MobclixAdView mobclixAdView) {
        this.dn.onAdClicked(Collections.emptyMap());
        Log.d(aw.d(), "Mobclix AdView ad clicked.");
    }

    public final void onCustomAdTouchThrough(MobclixAdView mobclixAdView, String str) {
        this.dn.onAdClicked(Collections.emptyMap());
        Log.d(aw.d(), "Mobclix AdView custom ad clicked.");
    }

    public final String keywords() {
        Log.d(aw.d(), "Mobclix keyword callback.");
        return null;
    }

    public final String query() {
        Log.d(aw.d(), "Mobclix query callback.");
        return null;
    }
}
