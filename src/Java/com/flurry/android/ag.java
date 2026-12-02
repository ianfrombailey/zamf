package com.flurry.android;

import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.CopyOnWriteArrayList;

final class ag {
    private FlurryAds by;

    ag(FlurryAds flurryAds) {
        this.by = flurryAds;
    }

    final List<SdkAdLog> a(List<cz> list) {
        CopyOnWriteArrayList copyOnWriteArrayList = new CopyOnWriteArrayList();
        for (cz czVar : list) {
            SdkAdLog sdkAdLog = new SdkAdLog();
            sdkAdLog.b(Long.valueOf(czVar.au()));
            sdkAdLog.c(czVar.at());
            CopyOnWriteArrayList copyOnWriteArrayList2 = new CopyOnWriteArrayList();
            synchronized (czVar) {
                for (bu buVar : czVar.av()) {
                    if (buVar.ai()) {
                        SdkAdEvent sdkAdEvent = new SdkAdEvent();
                        sdkAdEvent.a(buVar.getType());
                        sdkAdEvent.a(Long.valueOf(buVar.M()));
                        Map<String, String> params = buVar.getParams();
                        HashMap map = new HashMap();
                        for (Map.Entry<String, String> entry : params.entrySet()) {
                            map.put(entry.getKey(), entry.getValue());
                        }
                        sdkAdEvent.a(map);
                        copyOnWriteArrayList2.add(sdkAdEvent);
                    }
                }
            }
            sdkAdLog.g(copyOnWriteArrayList2);
            copyOnWriteArrayList.add(sdkAdLog);
        }
        this.by.d(list);
        return copyOnWriteArrayList;
    }
}
