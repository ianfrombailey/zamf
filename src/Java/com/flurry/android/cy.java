package com.flurry.android;

import android.content.Context;
import java.util.Collections;
import java.util.HashMap;
import java.util.Locale;

final class cy implements bq {
    private static final bq fa;

    cy() {
    }

    static {
        HashMap map = new HashMap();
        map.put("Admob".toUpperCase(Locale.US), new da());
        map.put("Millennial Media".toUpperCase(Locale.US), new cd());
        map.put("InMobi".toUpperCase(Locale.US), new b());
        map.put("Mobclix".toUpperCase(Locale.US), new al());
        map.put("Jumptap".toUpperCase(Locale.US), new be());
        fa = new bb(Collections.unmodifiableMap(map));
    }

    @Override
    public final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        return fa.a(context, flurryAds, czVar, adUnit);
    }
}
