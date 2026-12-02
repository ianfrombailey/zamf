package com.flurry.android;

import android.util.Log;
import com.inmobi.androidsdk.IMAdInterstitial;
import com.inmobi.androidsdk.IMAdInterstitialListener;
import com.inmobi.androidsdk.IMAdRequest;
import java.util.Collections;

final class ca implements IMAdInterstitialListener {
    private u en;

    ca(u uVar) {
        this.en = uVar;
    }

    public final void onAdRequestFailed(IMAdInterstitial iMAdInterstitial, IMAdRequest.ErrorCode errorCode) {
        this.en.onRenderFailed(Collections.emptyMap());
        Log.d(u.d(), "InMobi imAdView ad request failed.");
    }

    public final void onAdRequestLoaded(IMAdInterstitial iMAdInterstitial) {
        this.en.onAdFilled(Collections.emptyMap());
        Log.d(u.d(), "InMobi Interstitial ad request completed.");
        if (IMAdInterstitial.State.READY.equals(iMAdInterstitial.getState())) {
            this.en.onAdShown(Collections.emptyMap());
            iMAdInterstitial.show();
        }
    }

    public final void onDismissAdScreen(IMAdInterstitial iMAdInterstitial) {
        this.en.onAdClosed(Collections.emptyMap());
        Log.d(u.d(), "InMobi Interstitial ad dismissed.");
    }

    public final void onShowAdScreen(IMAdInterstitial iMAdInterstitial) {
        Log.d(u.d(), "InMobi Interstitial ad shown.");
    }

    public final void onLeaveApplication(IMAdInterstitial iMAdInterstitial) {
        Log.d(u.d(), "InMobi onLeaveApplication");
    }
}
