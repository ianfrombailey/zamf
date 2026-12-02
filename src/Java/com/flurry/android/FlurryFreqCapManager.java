package com.flurry.android;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;

public class FlurryFreqCapManager {
    private static FlurryFreqCapManager eC;
    private HashMap<String, FlurryFreqCapInfo> eD = new HashMap<>();

    FlurryFreqCapManager() {
    }

    static FlurryFreqCapManager an() {
        if (eC == null) {
            eC = new FlurryFreqCapManager();
        }
        return eC;
    }

    public HashMap<String, FlurryFreqCapInfo> getFreqCapInfoMap() {
        return this.eD;
    }

    final void a(FlurryFreqCapInfo flurryFreqCapInfo) {
        try {
            if (flurryFreqCapInfo.getIdHash().length() != 0) {
                synchronized (this) {
                    try {
                        if (this.eD.containsKey(flurryFreqCapInfo.getIdHash())) {
                            this.eD.remove(flurryFreqCapInfo.getIdHash());
                            if (flurryFreqCapInfo.getNewCap() != -1) {
                                this.eD.put(flurryFreqCapInfo.getIdHash(), flurryFreqCapInfo);
                            }
                        } else {
                            this.eD.put(flurryFreqCapInfo.getIdHash(), flurryFreqCapInfo);
                        }
                    } catch (Throwable th) {
                        throw th;
                    }
                }
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    final FlurryFreqCapInfo y(String str) {
        FlurryFreqCapInfo flurryFreqCapInfo;
        try {
            synchronized (this) {
                flurryFreqCapInfo = this.eD.containsKey(str) ? this.eD.get(str) : null;
            }
            return flurryFreqCapInfo;
        } catch (Exception e) {
            e.printStackTrace();
            return null;
        }
    }

    final List<FlurryFreqCapInfo> ao() {
        ArrayList arrayList;
        try {
            synchronized (this) {
                try {
                    arrayList = new ArrayList();
                    Iterator<FlurryFreqCapInfo> it = getFreqCapInfoMap().values().iterator();
                    while (it.hasNext()) {
                        arrayList.add(it.next().getCopy());
                    }
                } catch (Throwable th) {
                    throw th;
                }
            }
            return arrayList;
        } catch (Exception e) {
            e.printStackTrace();
            return null;
        }
    }

    final void z(String str) {
        try {
            synchronized (this) {
                try {
                    if (this.eD.containsKey(str)) {
                        this.eD.remove(str);
                    }
                } catch (Throwable th) {
                    throw th;
                }
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    final void ap() {
        try {
            synchronized (this) {
                for (FlurryFreqCapInfo flurryFreqCapInfo : ao()) {
                    if (d(flurryFreqCapInfo.getExpirationTime())) {
                        String str = "expiring adunit freq cap for idHash: " + flurryFreqCapInfo.getIdHash() + " adunit exp: " + flurryFreqCapInfo.getExpirationTime() + " device epoch" + System.currentTimeMillis();
                        z(flurryFreqCapInfo.getIdHash());
                    }
                }
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    static boolean d(long j) {
        return j <= System.currentTimeMillis();
    }
}
