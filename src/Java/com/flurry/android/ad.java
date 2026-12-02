package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;
import android.widget.RelativeLayout;
import java.util.Collections;
import java.util.HashMap;
import java.util.Map;

final class ad extends ck {
    private static final Map<String, Integer> at;

    ad() {
    }

    static {
        HashMap map = new HashMap();
        map.put("b", 12);
        map.put("t", 10);
        map.put("m", 15);
        map.put("c", 14);
        map.put("l", 9);
        map.put("r", 11);
        at = Collections.unmodifiableMap(map);
    }

    @Override
    public final int l() {
        return -1;
    }

    @Override
    public final ViewGroup.LayoutParams a(Context context, AdSpaceLayout adSpaceLayout) {
        RelativeLayout.LayoutParams layoutParams = new RelativeLayout.LayoutParams(b(context, adSpaceLayout), c(context, adSpaceLayout));
        String[] strArrSplit = adSpaceLayout.getAlignment().toString().split("-");
        if (strArrSplit.length == 2) {
            Integer numD = d(strArrSplit[0]);
            if (numD != null) {
                layoutParams.addRule(numD.intValue());
            }
            Integer numD2 = d(strArrSplit[1]);
            if (numD2 != null) {
                layoutParams.addRule(numD2.intValue());
            }
        }
        return layoutParams;
    }

    private static Integer d(String str) {
        return at.get(str);
    }
}
