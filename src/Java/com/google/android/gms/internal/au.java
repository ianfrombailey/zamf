package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;

public class au implements Parcelable.Creator {
    static void a(at atVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, atVar.u());
        ad.a(parcel, 2, atVar.Y(), false);
        ad.a(parcel, 3, (Parcelable) atVar.Z(), i, false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return m(x0);
    }

    public at m(Parcel parcel) {
        aq aqVar = null;
        int iC = ac.c(parcel);
        int iF = 0;
        Parcel parcelY = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    parcelY = ac.y(parcel, iB);
                    break;
                case 3:
                    aqVar = (aq) ac.a(parcel, iB, aq.CREATOR);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new at(iF, parcelY, aqVar);
    }

    @Override
    public Object[] newArray(int x0) {
        return s(x0);
    }

    public at[] s(int i) {
        return new at[i];
    }
}
