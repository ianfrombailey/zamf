package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class ep implements Parcelable.Creator {
    static void a(eq.g gVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = gVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, gVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, gVar.getDepartment(), true);
        }
        if (setBy.contains(3)) {
            ad.a(parcel, 3, gVar.getDescription(), true);
        }
        if (setBy.contains(4)) {
            ad.a(parcel, 4, gVar.getEndDate(), true);
        }
        if (setBy.contains(5)) {
            ad.a(parcel, 5, gVar.getLocation(), true);
        }
        if (setBy.contains(6)) {
            ad.a(parcel, 6, gVar.getName(), true);
        }
        if (setBy.contains(7)) {
            ad.a(parcel, 7, gVar.isPrimary());
        }
        if (setBy.contains(8)) {
            ad.a(parcel, 8, gVar.getStartDate(), true);
        }
        if (setBy.contains(9)) {
            ad.a(parcel, 9, gVar.getTitle(), true);
        }
        if (setBy.contains(10)) {
            ad.c(parcel, 10, gVar.getType());
        }
        ad.C(parcel, iD);
    }

    public eq.g E(Parcel parcel) {
        int iF = 0;
        String strL = null;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        String strL2 = null;
        boolean zC = false;
        String strL3 = null;
        String strL4 = null;
        String strL5 = null;
        String strL6 = null;
        String strL7 = null;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    strL7 = ac.l(parcel, iB);
                    hashSet.add(2);
                    break;
                case 3:
                    strL6 = ac.l(parcel, iB);
                    hashSet.add(3);
                    break;
                case 4:
                    strL5 = ac.l(parcel, iB);
                    hashSet.add(4);
                    break;
                case 5:
                    strL4 = ac.l(parcel, iB);
                    hashSet.add(5);
                    break;
                case 6:
                    strL3 = ac.l(parcel, iB);
                    hashSet.add(6);
                    break;
                case 7:
                    zC = ac.c(parcel, iB);
                    hashSet.add(7);
                    break;
                case 8:
                    strL2 = ac.l(parcel, iB);
                    hashSet.add(8);
                    break;
                case 9:
                    strL = ac.l(parcel, iB);
                    hashSet.add(9);
                    break;
                case 10:
                    iF = ac.f(parcel, iB);
                    hashSet.add(10);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new eq.g(hashSet, iF2, strL7, strL6, strL5, strL4, strL3, zC, strL2, strL, iF);
    }

    public eq.g[] Y(int i) {
        return new eq.g[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return E(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return Y(x0);
    }
}
