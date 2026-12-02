package com.flurry.android;

import android.content.Context;
import android.os.AsyncTask;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;

final class aj {
    Context bE;
    private Map<String, List<AdUnit>> bF = new HashMap();
    private bw bG;

    aj() {
    }

    final void b(List<AdUnit> list) {
        synchronized (this.bF) {
            for (AdUnit adUnit : list) {
                if (adUnit.getIdHash().length() > 0) {
                    FlurryFreqCapManager.an().a(new FlurryFreqCapInfo(adUnit.getIdHash().toString(), adUnit.getServeTime().longValue(), adUnit.getExpirationTime().longValue(), adUnit.getNewCap().intValue(), adUnit.getPreviousCap().intValue(), adUnit.getPreviousCapType().intValue()));
                }
                String string = adUnit.getAdSpace().toString();
                List<AdUnit> arrayList = this.bF.get(string);
                if (arrayList == null) {
                    arrayList = new ArrayList<>();
                }
                arrayList.add(adUnit);
                this.bF.put(string, arrayList);
            }
        }
    }

    final synchronized void b(String str, String str2) {
        List<AdUnit> list = this.bF.get(str);
        if (list != null) {
            Iterator<AdUnit> it = list.iterator();
            while (it.hasNext()) {
                if (it.next().getGroupId().toString().equals(str2)) {
                    it.remove();
                }
            }
        }
        c(str, 0);
    }

    final synchronized void a(String str, int i) {
        List<AdUnit> list = this.bF.get(str);
        if (list != null) {
            if (i <= -1 || i > list.size()) {
                this.bF.put(str, new ArrayList());
            } else if (i > 0) {
                list.subList(0, i).clear();
                this.bF.put(str, list);
            }
        }
        c(str, 0);
    }

    // the first unexpired ad unit with frames for the space, taken out of the cache; a refill is started either way.
    final synchronized AdUnit h(String str) {
        List<AdUnit> list = this.bF.get(str);
        if (list != null) {
            Iterator<AdUnit> it = list.iterator();
            while (it.hasNext()) {
                AdUnit next = it.next();
                if (bd.b(next.getExpiration().longValue()) && next.getAdFrames().size() > 0) {
                    it.remove();
                    c(str, 0);
                    return next;
                }
            }
        }
        c(str, 0);
        return null;
    }

    final synchronized List<AdUnit> b(String str, int i) {
        ArrayList arrayList;
        arrayList = new ArrayList();
        List<AdUnit> list = this.bF.get(str);
        if (list != null) {
            Iterator<AdUnit> it = list.iterator();
            while (it.hasNext() && arrayList.size() <= i) {
                AdUnit next = it.next();
                if (bd.b(next.getExpiration().longValue()) && next.getCombinable().intValue() == 1 && next.getAdFrames().size() > 0) {
                    arrayList.add(next);
                    it.remove();
                }
            }
        }
        c(str, 0);
        return arrayList;
    }

    final synchronized boolean i(String str) {
        boolean z;
        List<AdUnit> list = this.bF.get(str);
        if (list == null || list.isEmpty()) {
            z = false;
        } else {
            Iterator<AdUnit> it = list.iterator();
            while (it.hasNext()) {
                if (bd.b(it.next().getExpiration().longValue())) {
                    z = true;
                }
            }
            z = false;
        }
        return z;
    }

    private synchronized void c(String str, int i) {
        List<AdUnit> list = this.bF.get(str);
        FlurryAdSize flurryAdSizeA = (list == null || list.size() <= 0 || list.get(0).getAdFrames().size() <= 0 || list.get(0).getAdFrames().get(0).getAdSpaceLayout() == null) ? FlurryAdSize.BANNER_BOTTOM : FlurryAdSize.a(list.get(0).getAdFrames().get(0).getAdSpaceLayout());
        if (c(list)) {
            String str2 = "Starting AsyncAdTask from EnsureCacheNotEmpty size: " + (list != null ? Integer.toString(list.size()) : "") + " wait: " + Integer.toString(0);
            FlurryAds flurryAds = FlurryAds.getInstance();
            flurryAds.getClass();
            this.bG = new bw(flurryAds, this.bE, str, flurryAdSizeA);
            this.bG.execute(new Void[0]);
        }
    }

    // true when fewer than two units are cached and no fetch is running.
    private synchronized boolean c(List<AdUnit> list) {
        if ((list == null || list.size() < 2) && (this.bG == null || this.bG.getStatus().equals(AsyncTask.Status.FINISHED))) {
            return true;
        }
        if (this.bG != null) {
            this.bG.getStatus().equals(AsyncTask.Status.FINISHED);
        }
        return false;
    }
}
