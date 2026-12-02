package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class eg implements Parcelable.Creator {
    static void a(ef efVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = efVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, efVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, efVar.getId(), true);
        }
        if (setBy.contains(4)) {
            ad.a(parcel, 4, (Parcelable) efVar.bP(), i, true);
        }
        if (setBy.contains(5)) {
            ad.a(parcel, 5, efVar.getStartDate(), true);
        }
        if (setBy.contains(6)) {
            ad.a(parcel, 6, (Parcelable) efVar.bQ(), i, true);
        }
        if (setBy.contains(7)) {
            ad.a(parcel, 7, efVar.getType(), true);
        }
        ad.C(parcel, iD);
    }

    public ef[] Q(int i) {
        return new ef[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return w(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return Q(x0);
    }

    public ef w(Parcel parcel) {
        String strL = null;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        int iF = 0;
        ed edVar = null;
        String strL2 = null;
        ed edVar2 = null;
        String strL3 = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    strL3 = ac.l(parcel, iB);
                    hashSet.add(2);
                    break;
                case 3:
                default:
                    ac.b(parcel, iB);
                    break;
                case 4:
                    ed edVar3 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(4);
                    edVar2 = edVar3;
                    break;
                case 5:
                    strL2 = ac.l(parcel, iB);
                    hashSet.add(5);
                    break;
                case 6:
                    ed edVar4 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(6);
                    edVar = edVar4;
                    break;
                case 7:
                    strL = ac.l(parcel, iB);
                    hashSet.add(7);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new ef(hashSet, iF, strL3, edVar2, strL2, edVar, strL);
    }
}
