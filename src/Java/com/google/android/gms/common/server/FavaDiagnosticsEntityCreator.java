package com.google.android.gms.common.server;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class FavaDiagnosticsEntityCreator implements Parcelable.Creator<FavaDiagnosticsEntity> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(FavaDiagnosticsEntity favaDiagnosticsEntity, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, favaDiagnosticsEntity.T);
        ad.a(parcel, 2, favaDiagnosticsEntity.namespace, false);
        ad.c(parcel, 3, favaDiagnosticsEntity.typeNum);
        ad.C(parcel, iD);
    }

    @Override
    public FavaDiagnosticsEntity createFromParcel(Parcel parcel) {
        int iF = 0;
        int iC = ac.c(parcel);
        String strL = null;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 2:
                    strL = ac.l(parcel, iB);
                    break;
                case 3:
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
        return new FavaDiagnosticsEntity(iF2, strL, iF);
    }

    @Override
    public FavaDiagnosticsEntity[] newArray(int size) {
        return new FavaDiagnosticsEntity[size];
    }

}
