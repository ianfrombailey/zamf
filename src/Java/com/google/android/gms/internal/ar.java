package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.ArrayList;

public class ar implements Parcelable.Creator {
    static void a(aq aqVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, aqVar.u());
        ad.b(parcel, 2, aqVar.V(), false);
        ad.a(parcel, 3, aqVar.W(), false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return k(x0);
    }

    public aq k(Parcel parcel) {
        String strL = null;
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
                    arrayListC = ac.c(parcel, iB, aq.a.CREATOR);
                    break;
                case 3:
                    strL = ac.l(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new aq(iF, arrayListC, strL);
    }

    @Override
    public Object[] newArray(int x0) {
        return q(x0);
    }

    public aq[] q(int i) {
        return new aq[i];
    }
}
