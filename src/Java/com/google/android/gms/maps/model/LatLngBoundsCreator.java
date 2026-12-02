package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class LatLngBoundsCreator implements Parcelable.Creator<LatLngBounds> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(LatLngBounds latLngBounds, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, latLngBounds.u());
        ad.a(parcel, 2, (Parcelable) latLngBounds.southwest, i, false);
        ad.a(parcel, 3, (Parcelable) latLngBounds.northeast, i, false);
        ad.C(parcel, iD);
    }

    @Override
    public LatLngBounds createFromParcel(Parcel parcel) {
        LatLng latLng;
        LatLng latLng2;
        int iF;
        LatLng latLng3 = null;
        int iC = ac.c(parcel);
        int i = 0;
        LatLng latLng4 = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    LatLng latLng5 = latLng3;
                    latLng2 = latLng4;
                    iF = ac.f(parcel, iB);
                    latLng = latLng5;
                    break;
                case 2:
                    LatLng latLng6 = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    iF = i;
                    latLng = latLng3;
                    latLng2 = latLng6;
                    break;
                case 3:
                    latLng = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    latLng2 = latLng4;
                    iF = i;
                    break;
                default:
                    ac.b(parcel, iB);
                    latLng = latLng3;
                    latLng2 = latLng4;
                    iF = i;
                    break;
            }
            i = iF;
            latLng4 = latLng2;
            latLng3 = latLng;
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new LatLngBounds(i, latLng4, latLng3);
    }

    @Override
    public LatLngBounds[] newArray(int size) {
        return new LatLngBounds[size];
    }

}
