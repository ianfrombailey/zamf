package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;
import java.lang.ref.WeakReference;
import java.util.HashMap;
import java.util.Map;

final class dc {
    private Map<String, bf> fj = new HashMap();
    private Map<String, WeakReference<ac>> fk = new HashMap();

    dc() {
    }

    final synchronized ac A(String str) {
        return this.fk.containsKey(str) ? this.fk.get(str).get() : null;
    }

    final synchronized ac a(FlurryAds flurryAds, Context context, ViewGroup viewGroup, String str) {
        ac acVar;
        WeakReference<ac> weakReference = this.fk.get(str);
        if (weakReference == null) {
            acVar = new ac(flurryAds, context, str, viewGroup);
            this.fk.put(str, new WeakReference<>(acVar));
        } else {
            acVar = weakReference.get();
            if (acVar == null || context != acVar.getContext()) {
                acVar = new ac(flurryAds, context, str, viewGroup);
                weakReference.clear();
                this.fk.put(str, new WeakReference<>(acVar));
            }
        }
        return acVar;
    }

    final synchronized void B(String str) {
        this.fk.remove(str);
    }

    final synchronized void a(String str, bf bfVar) {
        this.fj.put(str, bfVar);
    }

    final synchronized bf n(String str) {
        return this.fj.get(str);
    }

    final synchronized void o(String str) {
        this.fj.remove(str);
    }
}
