package com.google.android.gms.internal;

import android.database.CursorWindow;
import android.os.Parcel;
import android.os.Parcelable;

public class l implements Parcelable.Creator {
    static void a(k kVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.a(parcel, 1, kVar.U, false);
        ad.c(parcel, 1000, kVar.T);
        ad.a(parcel, 2, (Parcelable[]) kVar.W, i, false);
        ad.c(parcel, 3, kVar.p);
        ad.a(parcel, 4, kVar.X, false);
        ad.C(parcel, iD);
    }

    public k a(Parcel parcel) {
        k kVar = new k();
        int iC = ac.c(parcel);
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    kVar.U = ac.w(parcel, iB);
                    break;
                case 2:
                    kVar.W = (CursorWindow[]) ac.b(parcel, iB, CursorWindow.CREATOR);
                    break;
                case 3:
                    kVar.p = ac.f(parcel, iB);
                    break;
                case 4:
                    kVar.X = ac.n(parcel, iB);
                    break;
                case 1000:
                    kVar.T = ac.f(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        kVar.g();
        return kVar;
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return a(x0);
    }

    public k[] f(int i) {
        return new k[i];
    }

    @Override
    public Object[] newArray(int x0) {
        return f(x0);
    }
}
