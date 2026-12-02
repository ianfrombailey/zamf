package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.util.Log;
import com.jumptap.adtag.JtAdView;
import com.jumptap.adtag.JtAdWidgetSettings;
import com.jumptap.adtag.JtAdWidgetSettingsFactory;
import com.jumptap.adtag.utils.JtException;

class e extends AdNetworkView {
    private static final String d = e.class.getSimpleName();
    private final String g;

    static String d() {
        return d;
    }

    e(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle) {
        super(context, flurryAds, czVar, adCreative);
        this.g = bundle.getString("com.flurry.jumptap.PUBLISHER_ID");
        setFocusable(true);
    }

    @Override
    public void initLayout(Context context) {
        JtAdView jtAdView;
        JtAdWidgetSettings jtAdWidgetSettingsCreateWidgetSettings = JtAdWidgetSettingsFactory.createWidgetSettings();
        jtAdWidgetSettingsCreateWidgetSettings.setPublisherId(this.g);
        jtAdWidgetSettingsCreateWidgetSettings.setRefreshPeriod(0);
        jtAdWidgetSettingsCreateWidgetSettings.setShouldSendLocation(false);
        setGravity(17);
        try {
            jtAdView = new JtAdView((Activity) context, jtAdWidgetSettingsCreateWidgetSettings);
        } catch (JtException e) {
            Log.d(d, "Jumptap JtException when creating ad object.");
            jtAdView = null;
        }
        jtAdView.setAdViewListener(new aa(this));
        addView(jtAdView);
    }
}
