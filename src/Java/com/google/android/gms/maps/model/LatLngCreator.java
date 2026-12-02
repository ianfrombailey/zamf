package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class LatLngCreator implements Parcelable.Creator<LatLng> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(LatLng latLng, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, latLng.u());
        ad.a(parcel, 2, latLng.latitude);
        ad.a(parcel, 3, latLng.longitude);
        ad.C(parcel, iD);
    }

    @Override
    public LatLng createFromParcel(Parcel parcel) {
        double dJ = 0.0d;
        int iC = ac.c(parcel);
        int iF = 0;
        double dJ2 = 0.0d;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    dJ2 = ac.j(parcel, iB);
                    break;
                case 3:
                    dJ = ac.j(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new LatLng(iF, dJ2, dJ);
    }

    @Override
    public LatLng[] newArray(int size) {
        return new LatLng[size];
    }

}
