package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class eu implements Parcelable.Creator {
    static void a(eq.i iVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = iVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, iVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, iVar.isPrimary());
        }
        if (setBy.contains(3)) {
            ad.c(parcel, 3, iVar.getType());
        }
        if (setBy.contains(4)) {
            ad.a(parcel, 4, iVar.getValue(), true);
        }
        ad.C(parcel, iD);
    }

    public eq.i H(Parcel parcel) {
        int iF = 0;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        String strL = null;
        boolean zC = false;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    zC = ac.c(parcel, iB);
                    hashSet.add(2);
                    break;
                case 3:
                    iF = ac.f(parcel, iB);
                    hashSet.add(3);
                    break;
                case 4:
                    strL = ac.l(parcel, iB);
                    hashSet.add(4);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new eq.i(hashSet, iF2, zC, iF, strL);
    }

    public eq.i[] ab(int i) {
        return new eq.i[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return H(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return ab(x0);
    }
}
