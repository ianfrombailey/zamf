package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class et implements Parcelable.Creator {
    static void a(eq.h hVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = hVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, hVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, hVar.isPrimary());
        }
        if (setBy.contains(3)) {
            ad.a(parcel, 3, hVar.getValue(), true);
        }
        ad.C(parcel, iD);
    }

    public eq.h G(Parcel parcel) {
        boolean zC = false;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        String strL = null;
        int iF = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    zC = ac.c(parcel, iB);
                    hashSet.add(2);
                    break;
                case 3:
                    strL = ac.l(parcel, iB);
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
        return new eq.h(hashSet, iF, zC, strL);
    }

    public eq.h[] aa(int i) {
        return new eq.h[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return G(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return aa(x0);
    }
}
