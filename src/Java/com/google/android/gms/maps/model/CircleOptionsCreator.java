package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class CircleOptionsCreator implements Parcelable.Creator<CircleOptions> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(CircleOptions circleOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, circleOptions.u());
        ad.a(parcel, 2, (Parcelable) circleOptions.getCenter(), i, false);
        ad.a(parcel, 3, circleOptions.getRadius());
        ad.a(parcel, 4, circleOptions.getStrokeWidth());
        ad.c(parcel, 5, circleOptions.getStrokeColor());
        ad.c(parcel, 6, circleOptions.getFillColor());
        ad.a(parcel, 7, circleOptions.getZIndex());
        ad.a(parcel, 8, circleOptions.isVisible());
        ad.C(parcel, iD);
    }

    @Override
    public CircleOptions createFromParcel(Parcel parcel) {
        float fI = 0.0f;
        boolean zC = false;
        int iC = ac.c(parcel);
        LatLng latLng = null;
        double dJ = 0.0d;
        int iF = 0;
        int iF2 = 0;
        float fI2 = 0.0f;
        int iF3 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF3 = ac.f(parcel, iB);
                    break;
                case 2:
                    latLng = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    break;
                case 3:
                    dJ = ac.j(parcel, iB);
                    break;
                case 4:
                    fI2 = ac.i(parcel, iB);
                    break;
                case 5:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 6:
                    iF = ac.f(parcel, iB);
                    break;
                case 7:
                    fI = ac.i(parcel, iB);
                    break;
                case 8:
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
        return new CircleOptions(iF3, latLng, dJ, fI2, iF2, iF, fI, zC);
    }

    @Override
    public CircleOptions[] newArray(int size) {
        return new CircleOptions[size];
    }

}
