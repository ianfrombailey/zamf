package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import android.util.Log;
import android.widget.LinearLayout;
import com.mobclix.android.sdk.MobclixAdView;
import com.mobclix.android.sdk.MobclixIABRectangleMAdView;
import com.mobclix.android.sdk.MobclixMMABannerXLAdView;

class aw extends AdNetworkView {
    private static final String d = aw.class.getSimpleName();

    static String d() {
        return d;
    }

    aw(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative) {
        super(context, flurryAds, czVar, adCreative);
        setFocusable(true);
    }

    @Override
    public void initLayout(Context context) {
        MobclixAdView mobclixIABRectangleMAdView;
        int i;
        int i2 = 320;
        int height = getAdCreative().getHeight();
        int width = getAdCreative().getWidth();
        if (width >= 320 && height >= 50) {
            Log.d(d, "Determined Mobclix AdSize as BANNER");
            mobclixIABRectangleMAdView = new MobclixMMABannerXLAdView((Activity) context);
        } else if (width < 300 || height < 250) {
            Log.d(d, "Could not find Mobclix AdSize that matches size");
            mobclixIABRectangleMAdView = null;
        } else {
            Log.d(d, "Determined Mobclix AdSize as IAB_RECT");
            mobclixIABRectangleMAdView = new MobclixIABRectangleMAdView((Activity) context);
        }
        mobclixIABRectangleMAdView.addMobclixAdViewListener(new bj(this));
        if (mobclixIABRectangleMAdView instanceof MobclixMMABannerXLAdView) {
        }
        if (mobclixIABRectangleMAdView instanceof MobclixIABRectangleMAdView) {
            i = 250;
        } else {
            i2 = 300;
            i = 50;
        }
        float f = getResources().getDisplayMetrics().density;
        mobclixIABRectangleMAdView.setLayoutParams(new LinearLayout.LayoutParams((int) ((i2 * f) + 0.5f), (int) ((i * f) + 0.5f)));
        setGravity(17);
        addView(mobclixIABRectangleMAdView);
        mobclixIABRectangleMAdView.setRefreshTime(-1L);
    }
}
