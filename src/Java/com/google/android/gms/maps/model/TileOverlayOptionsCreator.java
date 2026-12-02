package com.google.android.gms.maps.model;

import android.os.IBinder;
import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class TileOverlayOptionsCreator implements Parcelable.Creator<TileOverlayOptions> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(TileOverlayOptions tileOverlayOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, tileOverlayOptions.u());
        ad.a(parcel, 2, tileOverlayOptions.ba(), false);
        ad.a(parcel, 3, tileOverlayOptions.isVisible());
        ad.a(parcel, 4, tileOverlayOptions.getZIndex());
        ad.C(parcel, iD);
    }

    @Override
    public TileOverlayOptions createFromParcel(Parcel parcel) {
        boolean zC = false;
        int iC = ac.c(parcel);
        IBinder iBinderM = null;
        float fI = 0.0f;
        int iF = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    iBinderM = ac.m(parcel, iB);
                    break;
                case 3:
                    zC = ac.c(parcel, iB);
                    break;
                case 4:
                    fI = ac.i(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new TileOverlayOptions(iF, iBinderM, zC, fI);
    }

    @Override
    public TileOverlayOptions[] newArray(int size) {
        return new TileOverlayOptions[size];
    }

}
