package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class eo implements Parcelable.Creator {
    static void a(eq.e eVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = eVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, eVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, eVar.getFamilyName(), true);
        }
        if (setBy.contains(3)) {
            ad.a(parcel, 3, eVar.getFormatted(), true);
        }
        if (setBy.contains(4)) {
            ad.a(parcel, 4, eVar.getGivenName(), true);
        }
        if (setBy.contains(5)) {
            ad.a(parcel, 5, eVar.getHonorificPrefix(), true);
        }
        if (setBy.contains(6)) {
            ad.a(parcel, 6, eVar.getHonorificSuffix(), true);
        }
        if (setBy.contains(7)) {
            ad.a(parcel, 7, eVar.getMiddleName(), true);
        }
        ad.C(parcel, iD);
    }

    public eq.e D(Parcel parcel) {
        String strL = null;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        int iF = 0;
        String strL2 = null;
        String strL3 = null;
        String strL4 = null;
        String strL5 = null;
        String strL6 = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    strL6 = ac.l(parcel, iB);
                    hashSet.add(2);
                    break;
                case 3:
                    strL5 = ac.l(parcel, iB);
                    hashSet.add(3);
                    break;
                case 4:
                    strL4 = ac.l(parcel, iB);
                    hashSet.add(4);
                    break;
                case 5:
                    strL3 = ac.l(parcel, iB);
                    hashSet.add(5);
                    break;
                case 6:
                    strL2 = ac.l(parcel, iB);
                    hashSet.add(6);
                    break;
                case 7:
                    strL = ac.l(parcel, iB);
                    hashSet.add(7);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new eq.e(hashSet, iF, strL6, strL5, strL4, strL3, strL2, strL);
    }

    public eq.e[] X(int i) {
        return new eq.e[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return D(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return X(x0);
    }
}
