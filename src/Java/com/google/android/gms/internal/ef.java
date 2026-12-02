package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.plus.model.moments.ItemScope;
import com.google.android.gms.plus.model.moments.Moment;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Set;

public final class ef extends an implements ae, Moment {
    public static final eg CREATOR = new eg();
    private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
    private final int T;
    private final Set<Integer> hS;
    private String iH;
    private String iN;
    private ed iQ;
    private ed iR;
    private String iw;

    static {
        hR.put("id", an.a.f("id", 2));
        hR.put("result", an.a.a("result", 4, ed.class));
        hR.put("startDate", an.a.f("startDate", 5));
        hR.put("target", an.a.a("target", 6, ed.class));
        hR.put("type", an.a.f("type", 7));
    }

    public ef() {
        this.T = 1;
        this.hS = new HashSet();
    }

    ef(Set<Integer> set, int i, String str, ed edVar, String str2, ed edVar2, String str3) {
        this.hS = set;
        this.T = i;
        this.iw = str;
        this.iQ = edVar;
        this.iH = str2;
        this.iR = edVar2;
        this.iN = str3;
    }

    public ef(Set<Integer> set, String str, ed edVar, String str2, ed edVar2, String str3) {
        this.hS = set;
        this.T = 1;
        this.iw = str;
        this.iQ = edVar;
        this.iH = str2;
        this.iR = edVar2;
        this.iN = str3;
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
                return this.iw;
            case 3:
            default:
                throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            case 4:
                return this.iQ;
            case 5:
                return this.iH;
            case 6:
                return this.iR;
            case 7:
                return this.iN;
        }
    }

    ed bP() {
        return this.iQ;
    }

    ed bQ() {
        return this.iR;
    }

    public ef bR() {
        return this;
    }

    Set<Integer> by() {
        return this.hS;
    }

    @Override
    public int describeContents() {
        eg egVar = CREATOR;
        return 0;
    }

    public boolean equals(Object obj) {
        if (!(obj instanceof ef)) {
            return false;
        }
        if (this == obj) {
            return true;
        }
        ef efVar = (ef) obj;
        for (an.a<?, ?> aVar : hR.values()) {
            if (a(aVar)) {
                if (!efVar.a(aVar) || !b(aVar).equals(efVar.b(aVar))) {
                    return false;
                }
            } else if (efVar.a(aVar)) {
                return false;
            }
        }
        return true;
    }

    @Override
    public Object freeze() {
        return bR();
    }

    @Override
    public String getId() {
        return this.iw;
    }

    @Override
    public ItemScope getResult() {
        return this.iQ;
    }

    @Override
    public String getStartDate() {
        return this.iH;
    }

    @Override
    public ItemScope getTarget() {
        return this.iR;
    }

    @Override
    public String getType() {
        return this.iN;
    }

    @Override
    public boolean hasId() {
        return this.hS.contains(2);
    }

    @Override
    public boolean hasResult() {
        return this.hS.contains(4);
    }

    @Override
    public boolean hasStartDate() {
        return this.hS.contains(5);
    }

    @Override
    public boolean hasTarget() {
        return this.hS.contains(6);
    }

    @Override
    public boolean hasType() {
        return this.hS.contains(7);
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
        eg egVar = CREATOR;
        eg.a(this, out, flags);
    }
}
