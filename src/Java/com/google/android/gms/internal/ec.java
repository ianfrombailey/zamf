package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.ArrayList;

public class ec implements Parcelable.Creator {
    static void a(eb ebVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.a(parcel, 1, ebVar.getDescription(), false);
        ad.c(parcel, 1000, ebVar.u());
        ad.b(parcel, 2, ebVar.bv(), false);
        ad.b(parcel, 3, ebVar.bw(), false);
        ad.a(parcel, 4, ebVar.bx());
        ad.C(parcel, iD);
    }

    public eb[] O(int i) {
        return new eb[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return u(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return O(x0);
    }

    public eb u(Parcel parcel) {
        boolean zC = false;
        ArrayList arrayListC = null;
        int iC = ac.c(parcel);
        ArrayList arrayListC2 = null;
        String strL = null;
        int iF = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    strL = ac.l(parcel, iB);
                    break;
                case 2:
                    arrayListC2 = ac.c(parcel, iB, ag.CREATOR);
                    break;
                case 3:
                    arrayListC = ac.c(parcel, iB, ag.CREATOR);
                    break;
                case 4:
                    zC = ac.c(parcel, iB);
                    break;
                case 1000:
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
        return new eb(iF, strL, arrayListC2, arrayListC, zC);
    }
}
