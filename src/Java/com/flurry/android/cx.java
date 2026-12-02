package com.flurry.android;

final class cx {
    private cx() {
    }

    static cz a(FlurryAds flurryAds, String str) {
        long jL = flurryAds.L();
        flurryAds.M();
        cz czVar = new cz(jL, str);
        flurryAds.a(czVar);
        return czVar;
    }

    static AdCreative b(AdSpaceLayout adSpaceLayout) {
        return new AdCreative(adSpaceLayout.getAdHeight().intValue(), adSpaceLayout.getAdWidth().intValue(), adSpaceLayout.getFormat().toString(), adSpaceLayout.getFix().toString(), adSpaceLayout.getAlignment().toString());
    }
}
