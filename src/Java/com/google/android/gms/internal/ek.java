package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class ek implements Parcelable.Creator {
    static void a(eq.b.a aVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = aVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, aVar.u());
        }
        if (setBy.contains(2)) {
            ad.c(parcel, 2, aVar.getLeftImageOffset());
        }
        if (setBy.contains(3)) {
            ad.c(parcel, 3, aVar.getTopImageOffset());
        }
        ad.C(parcel, iD);
    }

    public eq.b.a[] T(int i) {
        return new eq.b.a[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return z(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return T(x0);
    }

    public eq.b.a z(Parcel parcel) {
        int iF = 0;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        int iF2 = 0;
        int iF3 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF3 = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    iF2 = ac.f(parcel, iB);
                    hashSet.add(2);
                    break;
                case 3:
                    iF = ac.f(parcel, iB);
                    hashSet.add(3);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new eq.b.a(hashSet, iF3, iF2, iF);
    }
}
