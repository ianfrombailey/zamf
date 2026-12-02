package com.flurry.android;

import android.content.Context;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Iterator;
import java.util.List;

final class br implements bq {
    private final List<bq> dN;

    public br() {
        ArrayList arrayList = new ArrayList();
        arrayList.add(new cy());
        this.dN = Collections.unmodifiableList(arrayList);
    }

    @Override
    public final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        ao aoVarA = null;
        Iterator<bq> it = this.dN.iterator();
        while (it.hasNext() && (aoVarA = it.next().a(context, flurryAds, czVar, adUnit)) == null) {
        }
        return aoVarA;
    }
}
