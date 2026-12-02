package com.flurry.android;

import android.content.Context;
import java.util.Map;

public abstract class AdNetworkView extends p {
    private final AdCreative er;

    @Override
    public void stop() {
        super.stop();
    }

    public AdNetworkView(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative) {
        super(context, flurryAds, czVar);
        this.er = adCreative;
    }

    public AdCreative getAdCreative() {
        return this.er;
    }

    public void onAdFilled(Map<String, String> map) {
        super.a("filled", map);
    }

    public void onAdUnFilled(Map<String, String> map) {
        super.a("unfilled", map);
    }

    public void onAdShown(Map<String, String> map) {
        super.a("rendered", map);
    }

    public void onAdClicked(Map<String, String> map) {
        super.a("clicked", map);
    }

    public void onAdClosed(Map<String, String> map) {
        super.a("adClosed", map);
    }

    public void onRenderFailed(Map<String, String> map) {
        super.a("renderFailed", map);
    }
}
