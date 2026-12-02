package com.flurry.android;

import android.util.Log;
import com.google.ads.Ad;
import com.google.ads.AdListener;
import java.util.Collections;

final class ch implements AdListener {
    private ak es;

    ch(ak akVar) {
        this(akVar, (byte) 0);
    }

    private ch(ak akVar, byte b) {
        this.es = akVar;
    }

    public final void onReceiveAd(Ad ad) {
        if (ad == ak.a(this.es)) {
            this.es.onAdFilled(Collections.emptyMap());
            Log.d(ak.B(), "Admob Interstitial received takeover.");
            this.es.onAdShown(Collections.emptyMap());
            ak.a(this.es).show();
        }
    }

    public final void onFailedToReceiveAd(Ad ad, com.google.ads.AdRequest.ErrorCode errorCode) {
        this.es.onRenderFailed(Collections.emptyMap());
        Log.d(ak.B(), "Admob Interstitial failed to receive takeover.");
    }

    public final void onPresentScreen(Ad ad) {
        Log.d(ak.B(), "Admob Interstitial present on screen.");
    }

    public final void onDismissScreen(Ad ad) {
        this.es.onAdClosed(Collections.emptyMap());
        Log.i(ak.B(), "Admob Interstitial dismissed from screen.");
    }

    public final void onLeaveApplication(Ad ad) {
        this.es.onAdClicked(Collections.emptyMap());
        Log.i(ak.B(), "Admob Interstitial leave application.");
    }
}
