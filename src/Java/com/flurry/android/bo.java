package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.util.Log;
import com.jumptap.adtag.JtAdInterstitial;
import com.jumptap.adtag.JtAdWidgetSettings;
import com.jumptap.adtag.JtAdWidgetSettingsFactory;
import com.jumptap.adtag.utils.JtException;

final class bo extends m {
    private static final String d = bo.class.getSimpleName();
    private final String g;

    static String d() {
        return d;
    }

    public bo(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle) {
        super(context, flurryAds, czVar, adUnit);
        this.g = bundle.getString("com.flurry.jumptap.PUBLISHER_ID");
    }

    @Override
    public final void f() {
        JtAdInterstitial jtAdInterstitial;
        JtAdWidgetSettings jtAdWidgetSettingsCreateWidgetSettings = JtAdWidgetSettingsFactory.createWidgetSettings();
        jtAdWidgetSettingsCreateWidgetSettings.setPublisherId(this.g);
        jtAdWidgetSettingsCreateWidgetSettings.setRefreshPeriod(0);
        jtAdWidgetSettingsCreateWidgetSettings.setShouldSendLocation(false);
        try {
            jtAdInterstitial = new JtAdInterstitial((Activity) getContext(), jtAdWidgetSettingsCreateWidgetSettings);
        } catch (JtException e) {
            Log.d(d, "Jumptap JtException when creating ad object.");
            jtAdInterstitial = null;
        }
        jtAdInterstitial.setAdViewListener(new ah(this));
        jtAdInterstitial.showAsPopup();
    }
}
