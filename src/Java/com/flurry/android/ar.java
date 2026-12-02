package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.util.Log;
import com.millennialmedia.android.MMAdView;
import java.util.Hashtable;

final class ar extends m {
    private static final String d = ar.class.getSimpleName();
    private boolean bL;
    private final String g;

    static boolean a(ar arVar) {
        return arVar.bL;
    }

    static String d() {
        return d;
    }

    public ar(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        super(context, flurryAds, czVar, adUnit);
        this.g = bundle.getString("com.flurry.millennial.MYAPID");
    }

    @Override
    public final void f() {
        MMAdView mMAdView = new MMAdView((Activity) getContext(), this.g, "MMFullScreenAdTransition", true, (Hashtable) null);
        mMAdView.setId(1897808290);
        mMAdView.setListener(new cc(this));
        mMAdView.fetch();
        this.bL = mMAdView.display();
        if (this.bL) {
            Log.d(d, "Millennial MMAdView Interstitial ad displayed immediately:" + System.currentTimeMillis() + " " + this.bL);
        } else {
            Log.d(d, "Millennial MMAdView Interstitial ad did not display immediately:" + System.currentTimeMillis() + " " + this.bL);
        }
    }
}
