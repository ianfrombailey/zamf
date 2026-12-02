package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;
import android.util.Log;
import com.google.ads.InterstitialAd;

final class ak extends m {
    private static final String d = ak.class.getSimpleName();
    private final boolean P;
    private final String bD;
    private final InterstitialAd bI;
    private final String g;

    static String B() {
        return d;
    }

    static InterstitialAd a(ak akVar) {
        return akVar.bI;
    }

    public ak(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        super(context, flurryAds, czVar, adUnit);
        this.g = bundle.getString("com.flurry.admob.MY_AD_UNIT_ID");
        this.bD = bundle.getString("com.flurry.admob.MYTEST_AD_DEVICE_ID");
        this.P = bundle.getBoolean("com.flurry.admob.test");
        this.bI = new InterstitialAd((Activity) getContext(), this.g);
        this.bI.setAdListener(new ch(this));
    }

    @Override
    public final void f() {
        com.google.ads.AdRequest adRequest = new com.google.ads.AdRequest();
        if (this.P) {
            Log.d(d, "Admob AdView set to Test Mode.");
            adRequest.addTestDevice(com.google.ads.AdRequest.TEST_EMULATOR);
            if (!TextUtils.isEmpty(this.bD)) {
                adRequest.addTestDevice(this.bD);
            }
        }
        this.bI.loadAd(adRequest);
    }
}
