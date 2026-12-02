package com.flurry.android;

import android.content.Context;
import android.util.Log;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

final class h implements bq {
    private static String d = h.class.getSimpleName();
    private static final Map<String, bq> o;

    h() {
    }

    static {
        HashMap map = new HashMap();
        map.put("FLURRY", new ba());
        map.put("THIRD_PARTY", new br());
        o = Collections.unmodifiableMap(map);
    }

    @Override
    public final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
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
        bq bqVar = o.get(str);
        if (bqVar == null) {
            Log.w(d, "Cannot create ad takeover for type: " + str);
            return null;
        }
        String str2 = "Creating ad takeover for type: " + str;
        return bqVar.a(context, flurryAds, czVar, adUnit);
    }
}
