package com.flurry.android;

final class cq extends bk {
    private FlurryAds ee;

    cq(FlurryAds flurryAds) {
        this.ee = flurryAds;
    }

    @Override
    public final void a() {
        this.ee.m("/postAdLog.do");
    }
}
