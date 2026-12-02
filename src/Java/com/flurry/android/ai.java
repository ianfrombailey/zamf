package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;
import android.util.DisplayMetrics;
import android.view.View;
import android.view.ViewGroup;
import android.widget.RelativeLayout;
import com.google.ads.AdSize;
import com.google.ads.AdView;
import java.util.Collections;
import java.util.HashMap;
import java.util.Map;
import java.util.Set;

final class ai extends AdNetworkView {
    private static final String bA = ai.class.getSimpleName();
    private static final int bB = AdSize.BANNER.getWidth();
    private static final Map<AdSize, AdSize> bC;
    private final boolean P;
    private final String bD;
    private final String g;

    static String z() {
        return bA;
    }

    static {
        HashMap map = new HashMap();
        map.put(new AdSize(bB, AdSize.IAB_LEADERBOARD.getHeight()), AdSize.IAB_LEADERBOARD);
        map.put(new AdSize(bB, AdSize.IAB_BANNER.getHeight()), AdSize.IAB_BANNER);
        map.put(new AdSize(bB, AdSize.BANNER.getHeight()), AdSize.BANNER);
        map.put(new AdSize(bB, AdSize.IAB_MRECT.getHeight()), AdSize.IAB_MRECT);
        bC = Collections.unmodifiableMap(map);
    }

    public ai(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle) {
        super(context, flurryAds, czVar, adCreative);
        this.g = bundle.getString("com.flurry.admob.MY_AD_UNIT_ID");
        this.bD = bundle.getString("com.flurry.admob.MYTEST_AD_DEVICE_ID");
        this.P = bundle.getBoolean("com.flurry.admob.test");
        setFocusable(true);
    }

    @Override
    public final void initLayout(Context context) {
        AdSize adSizeA;
        int width = getAdCreative().getWidth();
        int height = getAdCreative().getHeight();
        DisplayMetrics displayMetrics = context.getResources().getDisplayMetrics();
        int i = (int) (displayMetrics.heightPixels / displayMetrics.density);
        int i2 = (int) (displayMetrics.widthPixels / displayMetrics.density);
        if (width > 0 && width <= i2) {
            i2 = width;
        }
        if (height > 0 && height <= i) {
            i = height;
        }
        AdSize adSizeFindBestSize = new AdSize(i2, i).findBestSize(new AdSize[]{AdSize.IAB_LEADERBOARD, AdSize.IAB_BANNER, AdSize.BANNER, AdSize.IAB_MRECT});
        if (adSizeFindBestSize == null && width == 0 && height != 0) {
            adSizeFindBestSize = a(height);
        }
        if (adSizeFindBestSize == null) {
            db.d(bA, "Could not find Admob AdSize that matches {width = " + width + ", height " + height + "}");
            adSizeA = a(height);
        } else {
            adSizeA = adSizeFindBestSize;
        }
        db.c(bA, "Determined Admob AdSize as " + adSizeA + " that best matches {width = " + width + ", height = " + height + "}");
        AdView adView = new AdView((Activity) context, adSizeA, this.g);
        adView.setAdListener(new ae(this));
        setGravity(17);
        addView((View) adView, (ViewGroup.LayoutParams) new RelativeLayout.LayoutParams(adSizeA.getWidthInPixels(context), adSizeA.getHeightInPixels(context)));
        com.google.ads.AdRequest adRequest = new com.google.ads.AdRequest();
        if (this.P) {
            db.c(bA, "Admob AdView set to Test Mode.");
            adRequest.addTestDevice(com.google.ads.AdRequest.TEST_EMULATOR);
            if (!TextUtils.isEmpty(this.bD)) {
                adRequest.addTestDevice(this.bD);
            }
        }
        adView.loadAd(adRequest);
    }

    private static AdSize a(int i) {
        Set<AdSize> setKeySet = bC.keySet();
        return bC.get(new AdSize(bB, i).findBestSize((AdSize[]) setKeySet.toArray(new AdSize[setKeySet.size()])));
    }
}
