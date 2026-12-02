package com.flurry.android;

import android.content.Context;
import android.text.TextUtils;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

final class z implements k {
    private static final Map<String, k> ac;
    private static final String d = z.class.getSimpleName();

    z() {
    }

    static {
        HashMap map = new HashMap();
        map.put("Admob".toUpperCase(Locale.US), new da());
        map.put("Millennial Media".toUpperCase(Locale.US), new cd());
        map.put("InMobi".toUpperCase(Locale.US), new b());
        map.put("Mobclix".toUpperCase(Locale.US), new al());
        map.put("Jumptap".toUpperCase(Locale.US), new be());
        ac = Collections.unmodifiableMap(map);
    }

    @Override
    public final p b(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        if (context == null || flurryAds == null || czVar == null || adUnit == null) {
            return null;
        }
        List<AdFrame> adFrames = adUnit.getAdFrames();
        if (adFrames == null || adFrames.isEmpty()) {
            return null;
        }
        AdFrame adFrame = adFrames.get(0);
        if (adFrame == null) {
            return null;
        }
        String string = adFrame.getContent().toString();
        if (TextUtils.isEmpty(string)) {
            return null;
        }
        k kVar = ac.get(string.toUpperCase(Locale.US));
        if (kVar == null) {
            db.g(d, "Cannot create ad network view for type: " + string);
            return null;
        }
        String str = "Creating ad network view for type: " + string;
        p pVarB = kVar.b(context, flurryAds, czVar, adUnit);
        if (pVarB == null) {
            db.d(d, "Cannot create ad network view for type: " + string);
            return null;
        }
        if (pVarB != null) {
            pVarB.M = adUnit;
            return pVarB;
        }
        return pVarB;
    }
}
