package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;

public class am implements Parcelable.Creator {
    static void a(ak.a aVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, aVar.versionCode);
        ad.a(parcel, 2, aVar.bs, false);
        ad.c(parcel, 3, aVar.bt);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return h(x0);
    }

    public ak.a h(Parcel parcel) {
        int iF = 0;
        int iC = ac.c(parcel);
        String strL = null;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 2:
                    strL = ac.l(parcel, iB);
                    break;
                case 3:
                    iF = ac.f(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new ak.a(iF2, strL, iF);
    }

    public ak.a[] n(int i) {
        return new ak.a[i];
    }

    @Override
    public Object[] newArray(int x0) {
        return n(x0);
    }
}
