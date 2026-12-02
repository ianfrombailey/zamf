package com.flurry.android;

import android.util.Log;
import com.inmobi.androidsdk.IMAdListener;
import com.inmobi.androidsdk.IMAdRequest;
import com.inmobi.androidsdk.IMAdView;
import java.util.Collections;

final class as implements IMAdListener {
    private an bM;

    as(an anVar) {
        this.bM = anVar;
    }

    public final void onShowAdScreen(IMAdView iMAdView) {
        this.bM.onAdClicked(Collections.emptyMap());
        Log.d(an.d(), "InMobi imAdView ad shown.");
    }

    public final void onDismissAdScreen(IMAdView iMAdView) {
        this.bM.onAdClosed(Collections.emptyMap());
        Log.d(an.d(), "InMobi imAdView dismiss ad.");
    }

    public final void onAdRequestFailed(IMAdView iMAdView, IMAdRequest.ErrorCode errorCode) {
        this.bM.onRenderFailed(Collections.emptyMap());
        Log.d(an.d(), "InMobi imAdView ad request failed.");
    }

    public final void onAdRequestCompleted(IMAdView iMAdView) {
        this.bM.onAdFilled(Collections.emptyMap());
        this.bM.onAdShown(Collections.emptyMap());
        Log.d(an.d(), "InMobi imAdView ad request completed.");
    }

    public final void onLeaveApplication(IMAdView iMAdView) {
        Log.d(an.d(), "InMobi onLeaveApplication");
    }
}
