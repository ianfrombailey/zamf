package com.google.android.gms.internal;

import android.os.Parcel;
import java.util.ArrayList;
import java.util.HashMap;

public final class ak implements ae, an.b {
    public static final al CREATOR = new al();
    private final int T;
    private final HashMap<String, Integer> bp;
    private final HashMap<Integer, String> bq;
    private final ArrayList<a> br;

    public static final class a implements ae {
        public static final am CREATOR = new am();
        final String bs;
        final int bt;
        final int versionCode;

        a(int i, String str, int i2) {
            this.versionCode = i;
            this.bs = str;
            this.bt = i2;
        }

        a(String str, int i) {
            this.versionCode = 1;
            this.bs = str;
            this.bt = i;
        }

        @Override
        public int describeContents() {
            am amVar = CREATOR;
            return 0;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            am amVar = CREATOR;
            am.a(this, out, flags);
        }
    }

    public ak() {
        this.T = 1;
        this.bp = new HashMap<>();
        this.bq = new HashMap<>();
        this.br = null;
    }

    ak(int i, ArrayList<a> arrayList) {
        this.T = i;
        this.bp = new HashMap<>();
        this.bq = new HashMap<>();
        this.br = null;
        a(arrayList);
    }

    private void a(ArrayList<a> arrayList) {
        for (a aVar : arrayList) {
            b(aVar.bs, aVar.bt);
        }
    }

    ArrayList<a> D() {
        ArrayList<a> arrayList = new ArrayList<>();
        for (String str : this.bp.keySet()) {
            arrayList.add(new a(str, this.bp.get(str).intValue()));
        }
        return arrayList;
    }

    @Override
    public int E() {
        return 7;
    }

    @Override
    public int F() {
        return 0;
    }

    public String a(Integer num) {
        return this.bq.get(num);
    }

    public ak b(String str, int i) {
        this.bp.put(str, Integer.valueOf(i));
        this.bq.put(Integer.valueOf(i), str);
        return this;
    }

    @Override
    public int describeContents() {
        al alVar = CREATOR;
        return 0;
    }

    @Override
    public Object e(Object num) {
        return a((Integer) num);
    }

    int u() {
        return this.T;
    }

    @Override
    public void writeToParcel(Parcel out, int flags) {
        al alVar = CREATOR;
        al.a(this, out, flags);
    }
}
