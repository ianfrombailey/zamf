package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.ArrayList;

public class as implements Parcelable.Creator {
    static void a(aq.a aVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, aVar.versionCode);
        ad.a(parcel, 2, aVar.className, false);
        ad.b(parcel, 3, aVar.bH, false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return l(x0);
    }

    public aq.a l(Parcel parcel) {
        ArrayList arrayListC = null;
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
                    arrayListC = ac.c(parcel, iB, aq.b.CREATOR);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new aq.a(iF, strL, arrayListC);
    }

    @Override
    public Object[] newArray(int x0) {
        return r(x0);
    }

    public aq.a[] r(int i) {
        return new aq.a[i];
    }
}
