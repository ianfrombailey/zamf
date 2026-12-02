package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;

public class ao implements Parcelable.Creator {
    static void a(an.a aVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, aVar.u());
        ad.c(parcel, 2, aVar.E());
        ad.a(parcel, 3, aVar.K());
        ad.c(parcel, 4, aVar.F());
        ad.a(parcel, 5, aVar.L());
        ad.a(parcel, 6, aVar.M(), false);
        ad.c(parcel, 7, aVar.N());
        ad.a(parcel, 8, aVar.P(), false);
        ad.a(parcel, 9, (Parcelable) aVar.R(), i, false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return i(x0);
    }

    public an.a i(Parcel parcel) {
        ai aiVar = null;
        int iF = 0;
        int iC = ac.c(parcel);
        String strL = null;
        String strL2 = null;
        boolean zC = false;
        int iF2 = 0;
        boolean zC2 = false;
        int iF3 = 0;
        int iF4 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF4 = ac.f(parcel, iB);
                    break;
                case 2:
                    iF3 = ac.f(parcel, iB);
                    break;
                case 3:
                    zC2 = ac.c(parcel, iB);
                    break;
                case 4:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 5:
                    zC = ac.c(parcel, iB);
                    break;
                case 6:
                    strL2 = ac.l(parcel, iB);
                    break;
                case 7:
                    iF = ac.f(parcel, iB);
                    break;
                case 8:
                    strL = ac.l(parcel, iB);
                    break;
                case 9:
                    aiVar = (ai) ac.a(parcel, iB, ai.CREATOR);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new an.a(iF4, iF3, zC2, iF2, zC, strL2, iF, strL, aiVar);
    }

    @Override
    public Object[] newArray(int x0) {
        return o(x0);
    }

    public an.a[] o(int i) {
        return new an.a[i];
    }
}
