package com.flurry.android;

import android.content.Context;
import android.widget.RelativeLayout;
import java.util.Map;

abstract class p extends RelativeLayout {
    private Context J;
    FlurryAds K;
    cz L;
    AdUnit M;
    int N;

    public abstract void initLayout(Context context);

    p(Context context, FlurryAds flurryAds, cz czVar) {
        super(context);
        this.J = context;
        this.K = flurryAds;
        this.L = czVar;
    }

    final void a(String str, Map<String, String> map) {
        String str2 = "AppSpotBannerView.onEvent " + str;
        this.K.a(this.L, str, true, map);
        if (this.M != null) {
            this.K.onEvent(new cw(str, map, this.J, this.M, this.L, this.N), this.K, 0);
        }
    }

    boolean shouldRotate() {
        return !this.M.getAdFrames().get(this.N).getAdSpaceLayout().getFormat().toString().equals("takeover");
    }

    public void stop() {
    }
}
