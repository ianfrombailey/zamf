package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;

public class cg implements Parcelable.Creator {
    static void a(cf cfVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.a(parcel, 1, cfVar.getRequestId(), false);
        ad.c(parcel, 1000, cfVar.u());
        ad.a(parcel, 2, cfVar.getExpirationTime());
        ad.a(parcel, 3, cfVar.aA());
        ad.a(parcel, 4, cfVar.getLatitude());
        ad.a(parcel, 5, cfVar.getLongitude());
        ad.a(parcel, 6, cfVar.aB());
        ad.c(parcel, 7, cfVar.aC());
        ad.C(parcel, iD);
    }

    public cf[] M(int i) {
        return new cf[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return t(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return M(x0);
    }

    public cf t(Parcel parcel) {
        double dJ = 0.0d;
        short sE = 0;
        int iC = ac.c(parcel);
        String strL = null;
        float fI = 0.0f;
        long jG = 0;
        double dJ2 = 0.0d;
        int iF = 0;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    strL = ac.l(parcel, iB);
                    break;
                case 2:
                    jG = ac.g(parcel, iB);
                    break;
                case 3:
                    sE = ac.e(parcel, iB);
                    break;
                case 4:
                    dJ2 = ac.j(parcel, iB);
                    break;
                case 5:
                    dJ = ac.j(parcel, iB);
                    break;
                case 6:
                    fI = ac.i(parcel, iB);
                    break;
                case 7:
                    iF = ac.f(parcel, iB);
                    break;
                case 1000:
                    iF2 = ac.f(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new cf(iF2, strL, iF, sE, dJ2, dJ, fI, jG);
    }
}
