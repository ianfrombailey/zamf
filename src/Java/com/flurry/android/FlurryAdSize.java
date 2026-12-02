package com.flurry.android;

public enum FlurryAdSize {
    BANNER_TOP(1),
    BANNER_BOTTOM(2),
    FULLSCREEN(3);

    private int et;

    FlurryAdSize(int i) {
        this.et = i;
    }

    final int getValue() {
        return this.et;
    }

    static FlurryAdSize a(AdSpaceLayout adSpaceLayout) {
        String string = adSpaceLayout.getFormat().toString();
        String[] strArrSplit = adSpaceLayout.getAlignment().toString().split("-");
        if (string.equals("takeover")) {
            return FULLSCREEN;
        }
        if (strArrSplit[0].equals("b")) {
            return BANNER_BOTTOM;
        }
        return BANNER_TOP;
    }
}
