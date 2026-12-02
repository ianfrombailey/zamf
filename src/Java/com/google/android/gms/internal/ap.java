package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;

public class ap implements Parcelable.Creator {
    static void a(aq.b bVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, bVar.versionCode);
        ad.a(parcel, 2, bVar.bI, false);
        ad.a(parcel, 3, (Parcelable) bVar.bJ, i, false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return j(x0);
    }

    public aq.b j(Parcel parcel) {
        an.a aVar = null;
        int iC = ac.c(parcel);
        int iF = 0;
        String strL = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    strL = ac.l(parcel, iB);
                    break;
                case 3:
                    aVar = (an.a) ac.a(parcel, iB, an.a.CREATOR);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new aq.b(iF, strL, aVar);
    }

    @Override
    public Object[] newArray(int x0) {
        return p(x0);
    }

    public aq.b[] p(int i) {
        return new aq.b[i];
    }
}
