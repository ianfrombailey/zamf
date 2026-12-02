package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class en implements Parcelable.Creator {
    static void a(eq.d dVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = dVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, dVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, dVar.getUrl(), true);
        }
        ad.C(parcel, iD);
    }

    public eq.d C(Parcel parcel) {
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        int iF = 0;
        String strL = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    strL = ac.l(parcel, iB);
                    hashSet.add(2);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new eq.d(hashSet, iF, strL);
    }

    public eq.d[] W(int i) {
        return new eq.d[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return C(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return W(x0);
    }
}
