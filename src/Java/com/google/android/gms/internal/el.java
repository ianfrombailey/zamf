package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.HashSet;
import java.util.Set;

public class el implements Parcelable.Creator {
    static void a(eq$b$b c0038b, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = c0038b.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, c0038b.u());
        }
        if (setBy.contains(2)) {
            ad.c(parcel, 2, c0038b.getHeight());
        }
        if (setBy.contains(3)) {
            ad.a(parcel, 3, c0038b.getUrl(), true);
        }
        if (setBy.contains(4)) {
            ad.c(parcel, 4, c0038b.getWidth());
        }
        ad.C(parcel, iD);
    }

    public eq$b$b A(Parcel parcel) {
        int iF = 0;
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        String strL = null;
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
                    strL = ac.l(parcel, iB);
                    hashSet.add(3);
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
        return new eq$b$b(hashSet, iF3, iF2, strL, iF);
    }

    public eq$b$b[] U(int i) {
        return new eq$b$b[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return A(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return U(x0);
    }
}
