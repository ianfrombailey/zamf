package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class ej implements Parcelable.Creator {
    static void a(eq.b bVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = bVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, bVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, (Parcelable) bVar.ce(), i, true);
        }
        if (setBy.contains(3)) {
            ad.a(parcel, 3, (Parcelable) bVar.cf(), i, true);
        }
        if (setBy.contains(4)) {
            ad.c(parcel, 4, bVar.getLayout());
        }
        ad.C(parcel, iD);
    }

    public eq.b[] S(int i) {
        return new eq.b[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return y(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return S(x0);
    }

    public eq.b y(Parcel parcel) {
        eq$b$b c0038b = null;
        int iF = 0;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        eq.b.a aVar = null;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    eq.b.a aVar2 = (eq.b.a) ac.a(parcel, iB, eq.b.a.CREATOR);
                    hashSet.add(2);
                    aVar = aVar2;
                    break;
                case 3:
                    eq$b$b c0038b2 = (eq$b$b) ac.a(parcel, iB, eq$b$b.CREATOR);
                    hashSet.add(3);
                    c0038b = c0038b2;
                    break;
                case 4:
                    iF = ac.f(parcel, iB);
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
        return new eq.b(hashSet, iF2, aVar, c0038b, iF);
    }
}
