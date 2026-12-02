package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.ArrayList;

public class al implements Parcelable.Creator {
    static void a(ak akVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, akVar.u());
        ad.b(parcel, 2, akVar.D(), false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return g(x0);
    }

    public ak g(Parcel parcel) {
        int iC = ac.c(parcel);
        int iF = 0;
        ArrayList arrayListC = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    arrayListC = ac.c(parcel, iB, ak.a.CREATOR);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new ak(iF, arrayListC);
    }

    public ak[] m(int i) {
        return new ak[i];
    }

    @Override
    public Object[] newArray(int x0) {
        return m(x0);
    }
}
