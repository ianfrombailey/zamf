package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;
import java.util.ArrayList;

public class PolylineOptionsCreator implements Parcelable.Creator<PolylineOptions> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(PolylineOptions polylineOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, polylineOptions.u());
        ad.b(parcel, 2, polylineOptions.getPoints(), false);
        ad.a(parcel, 3, polylineOptions.getWidth());
        ad.c(parcel, 4, polylineOptions.getColor());
        ad.a(parcel, 5, polylineOptions.getZIndex());
        ad.a(parcel, 6, polylineOptions.isVisible());
        ad.a(parcel, 7, polylineOptions.isGeodesic());
        ad.C(parcel, iD);
    }

    @Override
    public PolylineOptions createFromParcel(Parcel parcel) {
        float fI = 0.0f;
        boolean zC = false;
        int iC = ac.c(parcel);
        ArrayList arrayListC = null;
        boolean zC2 = false;
        int iF = 0;
        float fI2 = 0.0f;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 2:
                    arrayListC = ac.c(parcel, iB, LatLng.CREATOR);
                    break;
                case 3:
                    fI2 = ac.i(parcel, iB);
                    break;
                case 4:
                    iF = ac.f(parcel, iB);
                    break;
                case 5:
                    fI = ac.i(parcel, iB);
                    break;
                case 6:
                    zC2 = ac.c(parcel, iB);
                    break;
                case 7:
                    zC = ac.c(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new PolylineOptions(iF2, arrayListC, fI2, iF, fI, zC2, zC);
    }

    @Override
    public PolylineOptions[] newArray(int size) {
        return new PolylineOptions[size];
    }

}
