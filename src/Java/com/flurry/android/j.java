package com.flurry.android;

import android.content.Context;
import android.util.Log;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

final class j implements k {
    private static String d = j.class.getSimpleName();
    private static final Map<String, k> v;

    j() {
    }

    static {
        HashMap map = new HashMap();
        map.put("FLURRY", new t());
        map.put("THIRD_PARTY", new z());
        v = Collections.unmodifiableMap(map);
    }

    @Override
    public final p b(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        String str;
        List<AdFrame> adFrames;
        AdFrame adFrame;
        if (context == null || flurryAds == null || czVar == null || adUnit == null) {
            return null;
        }
        if (adUnit == null || (adFrames = adUnit.getAdFrames()) == null || adFrames.isEmpty() || (adFrame = adFrames.get(0)) == null) {
            str = null;
        } else {
            int iIntValue = adFrame.getBinding().intValue();
            if (adUnit.getCombinable().intValue() == 1 || iIntValue == 2 || iIntValue == 1 || iIntValue == 3) {
                str = "FLURRY";
            } else if (iIntValue == 4) {
                str = "THIRD_PARTY";
            } else {
                str = null;
            }
        }
        if (str == null) {
            return null;
        }
        k kVar = v.get(str);
        if (kVar == null) {
            Log.w(d, "Cannot create ad banner for type: " + str);
            return null;
        }
        String str2 = "Creating ad banner for type: " + str;
        return kVar.b(context, flurryAds, czVar, adUnit);
    }
}
