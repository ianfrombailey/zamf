package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;

public class ah implements Parcelable.Creator {
    static void a(ag agVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, agVar.getType());
        ad.c(parcel, 1000, agVar.u());
        ad.c(parcel, 2, agVar.v());
        ad.a(parcel, 3, agVar.w(), false);
        ad.a(parcel, 4, agVar.x(), false);
        ad.a(parcel, 5, agVar.getDisplayName(), false);
        ad.a(parcel, 6, agVar.y(), false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return e(x0);
    }

    public ag e(Parcel parcel) {
        int iF = 0;
        String strL = null;
        int iC = ac.c(parcel);
        String strL2 = null;
        String strL3 = null;
        String strL4 = null;
        int iF2 = 0;
        int iF3 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 2:
                    iF = ac.f(parcel, iB);
                    break;
                case 3:
                    strL4 = ac.l(parcel, iB);
                    break;
                case 4:
                    strL3 = ac.l(parcel, iB);
                    break;
                case 5:
                    strL2 = ac.l(parcel, iB);
                    break;
                case 6:
                    strL = ac.l(parcel, iB);
                    break;
                case 1000:
                    iF3 = ac.f(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new ag(iF3, iF2, iF, strL4, strL3, strL2, strL);
    }

    public ag[] k(int i) {
        return new ag[i];
    }

    @Override
    public Object[] newArray(int x0) {
        return k(x0);
    }
}
