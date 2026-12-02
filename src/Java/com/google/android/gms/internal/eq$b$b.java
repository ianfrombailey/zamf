package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.plus.model.people.Person;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Set;

// java can't nest a class named b inside a class named b, so the dex's eq$b$b is written at top level.
public final class eq$b$b extends an implements ae, Person.Cover.CoverPhoto {
    public static final el CREATOR = new el();
    private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
    private final int T;
    private int gA;
    private int gB;
    private String hE;
    private final Set<Integer> hS;

    static {
        hR.put("height", an.a.c("height", 2));
        hR.put("url", an.a.f("url", 3));
        hR.put("width", an.a.c("width", 4));
    }

    public eq$b$b() {
        this.T = 1;
        this.hS = new HashSet();
    }

    eq$b$b(Set<Integer> set, int i, int i2, String str, int i3) {
        this.hS = set;
        this.T = i;
        this.gB = i2;
        this.hE = str;
        this.gA = i3;
    }

    @Override
    public HashMap<String, an.a<?, ?>> G() {
        return hR;
    }

    @Override
    protected boolean a(an.a aVar) {
        return this.hS.contains(Integer.valueOf(aVar.N()));
    }

    @Override
    protected Object b(an.a aVar) {
        switch (aVar.N()) {
            case 2:
                return Integer.valueOf(this.gB);
            case 3:
                return this.hE;
            case 4:
                return Integer.valueOf(this.gA);
            default:
                throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
        }
    }

    Set<Integer> by() {
        return this.hS;
    }

    public eq$b$b ci() {
        return this;
    }

    @Override
    public int describeContents() {
        el elVar = CREATOR;
        return 0;
    }

    public boolean equals(Object obj) {
        if (!(obj instanceof eq$b$b)) {
            return false;
        }
        if (this == obj) {
            return true;
        }
        eq$b$b c0038b = (eq$b$b) obj;
        for (an.a<?, ?> aVar : hR.values()) {
            if (a(aVar)) {
                if (!c0038b.a(aVar) || !b(aVar).equals(c0038b.b(aVar))) {
                    return false;
                }
            } else if (c0038b.a(aVar)) {
                return false;
            }
        }
        return true;
    }

    @Override
    public Object freeze() {
        return ci();
    }

    @Override
    public int getHeight() {
        return this.gB;
    }

    @Override
    public String getUrl() {
        return this.hE;
    }

    @Override
    public int getWidth() {
        return this.gA;
    }

    @Override
    public boolean hasHeight() {
        return this.hS.contains(2);
    }

    @Override
    public boolean hasUrl() {
        return this.hS.contains(3);
    }

    @Override
    public boolean hasWidth() {
        return this.hS.contains(4);
    }

    public int hashCode() {
        int iHashCode = 0;
        Iterator<an.a<?, ?>> it = hR.values().iterator();
        while (true) {
            int i = iHashCode;
            if (!it.hasNext()) {
                return i;
            }
            an.a<?, ?> next = it.next();
            if (a(next)) {
                iHashCode = b(next).hashCode() + i + next.N();
            } else {
                iHashCode = i;
            }
        }
    }

    @Override
    protected Object j(String str) {
        return null;
    }

    @Override
    protected boolean k(String str) {
        return false;
    }

    int u() {
        return this.T;
    }

    @Override
    public void writeToParcel(Parcel out, int flags) {
        el elVar = CREATOR;
        el.a(this, out, flags);
    }
}
