package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;

public class aj implements Parcelable.Creator {
    static void a(ai aiVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, aiVar.u());
        ad.a(parcel, 2, (Parcelable) aiVar.B(), i, false);
        ad.C(parcel, iD);
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return f(x0);
    }

    public ai f(Parcel parcel) {
        int iC = ac.c(parcel);
        int iF = 0;
        ak akVar = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    akVar = (ak) ac.a(parcel, iB, ak.CREATOR);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new ai(iF, akVar);
    }

    public ai[] l(int i) {
        return new ai[i];
    }

    @Override
    public Object[] newArray(int x0) {
        return l(x0);
    }
}
