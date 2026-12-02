package com.flurry.android;

import com.google.ads.Ad;
import com.google.ads.AdListener;
import java.util.Collections;

final class ae implements AdListener {
    private ai au;

    ae(ai aiVar) {
        this(aiVar, (byte) 0);
    }

    private ae(ai aiVar, byte b) {
        this.au = aiVar;
    }

    public final void onReceiveAd(Ad ad) {
        this.au.onAdFilled(Collections.emptyMap());
        this.au.onAdShown(Collections.emptyMap());
        db.e(ai.z(), "Admob AdView received ad.");
    }

    public final void onFailedToReceiveAd(Ad ad, com.google.ads.AdRequest.ErrorCode errorCode) {
        this.au.onRenderFailed(Collections.emptyMap());
        db.g(ai.z(), "Admob AdView failed to receive ad.");
    }

    public final void onPresentScreen(Ad ad) {
        db.e(ai.z(), "Admob AdView present on screen.");
    }

    public final void onDismissScreen(Ad ad) {
        this.au.onAdClosed(Collections.emptyMap());
        db.e(ai.z(), "Admob AdView dismissed from screen.");
    }

    public final void onLeaveApplication(Ad ad) {
        this.au.onAdClicked(Collections.emptyMap());
        db.e(ai.z(), "Admob AdView leave application.");
    }
}
