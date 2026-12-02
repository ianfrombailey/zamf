package com.google.android.gms.internal;

import android.os.Parcel;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;

public class aq implements ae {
    public static final ar CREATOR = new ar();
    private final int T;
    private final HashMap<String, HashMap<String, an.a<?, ?>>> bE;
    private final ArrayList<a> bF;
    private final String bG;

    public static class a implements ae {
        public static final as CREATOR = new as();
        final ArrayList<b> bH;
        final String className;
        final int versionCode;

        a(int i, String str, ArrayList<b> arrayList) {
            this.versionCode = i;
            this.className = str;
            this.bH = arrayList;
        }

        a(String str, HashMap<String, an.a<?, ?>> map) {
            this.versionCode = 1;
            this.className = str;
            this.bH = a(map);
        }

        private static ArrayList<b> a(HashMap<String, an.a<?, ?>> map) {
            if (map == null) {
                return null;
            }
            ArrayList<b> arrayList = new ArrayList<>();
            for (String str : map.keySet()) {
                arrayList.add(new b(str, map.get(str)));
            }
            return arrayList;
        }

        HashMap<String, an.a<?, ?>> X() {
            HashMap<String, an.a<?, ?>> map = new HashMap<>();
            int size = this.bH.size();
            for (int i = 0; i < size; i++) {
                b bVar = this.bH.get(i);
                map.put(bVar.bI, bVar.bJ);
            }
            return map;
        }

        @Override
        public int describeContents() {
            as asVar = CREATOR;
            return 0;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            as asVar = CREATOR;
            as.a(this, out, flags);
        }
    }

    public static class b implements ae {
        public static final ap CREATOR = new ap();
        final String bI;
        final an.a<?, ?> bJ;
        final int versionCode;

        b(int i, String str, an.a<?, ?> aVar) {
            this.versionCode = i;
            this.bI = str;
            this.bJ = aVar;
        }

        b(String str, an.a<?, ?> aVar) {
            this.versionCode = 1;
            this.bI = str;
            this.bJ = aVar;
        }

        @Override
        public int describeContents() {
            ap apVar = CREATOR;
            return 0;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            ap apVar = CREATOR;
            ap.a(this, out, flags);
        }
    }

    aq(int i, ArrayList<a> arrayList, String str) {
        this.T = i;
        this.bF = null;
        this.bE = b(arrayList);
        this.bG = (String) x.d(str);
        T();
    }

    public aq(Class<? extends an> cls) {
        this.T = 1;
        this.bF = null;
        this.bE = new HashMap<>();
        this.bG = cls.getCanonicalName();
    }

    private static HashMap<String, HashMap<String, an.a<?, ?>>> b(ArrayList<a> arrayList) {
        HashMap<String, HashMap<String, an.a<?, ?>>> map = new HashMap<>();
        int size = arrayList.size();
        for (int i = 0; i < size; i++) {
            a aVar = arrayList.get(i);
            map.put(aVar.className, aVar.X());
        }
        return map;
    }

    public void T() {
        Iterator<String> it = this.bE.keySet().iterator();
        while (it.hasNext()) {
            HashMap<String, an.a<?, ?>> map = this.bE.get(it.next());
            Iterator<String> it2 = map.keySet().iterator();
            while (it2.hasNext()) {
                map.get(it2.next()).a(this);
            }
        }
    }

    public void U() {
        for (String str : this.bE.keySet()) {
            HashMap<String, an.a<?, ?>> map = this.bE.get(str);
            HashMap<String, an.a<?, ?>> map2 = new HashMap<>();
            for (String str2 : map.keySet()) {
                map2.put(str2, map.get(str2).J());
            }
            this.bE.put(str, map2);
        }
    }

    ArrayList<a> V() {
        ArrayList<a> arrayList = new ArrayList<>();
        for (String str : this.bE.keySet()) {
            arrayList.add(new a(str, this.bE.get(str)));
        }
        return arrayList;
    }

    public String W() {
        return this.bG;
    }

    public void a(Class<? extends an> cls, HashMap<String, an.a<?, ?>> map) {
        this.bE.put(cls.getCanonicalName(), map);
    }

    public boolean a(Class<? extends an> cls) {
        return this.bE.containsKey(cls.getCanonicalName());
    }

    @Override
    public int describeContents() {
        ar arVar = CREATOR;
        return 0;
    }

    public HashMap<String, an.a<?, ?>> n(String str) {
        return this.bE.get(str);
    }

    public String toString() {
        StringBuilder sb = new StringBuilder();
        for (String str : this.bE.keySet()) {
            sb.append(str).append(":\n");
            HashMap<String, an.a<?, ?>> map = this.bE.get(str);
            for (String str2 : map.keySet()) {
                sb.append("  ").append(str2).append(": ");
                sb.append(map.get(str2));
            }
        }
        return sb.toString();
    }

    int u() {
        return this.T;
    }

    @Override
    public void writeToParcel(Parcel out, int flags) {
        ar arVar = CREATOR;
        ar.a(this, out, flags);
    }
}
