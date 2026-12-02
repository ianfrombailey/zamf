package com.google.android.gms.maps.model;

import android.os.IBinder;
import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class MarkerOptionsCreator implements Parcelable.Creator<MarkerOptions> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(MarkerOptions markerOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, markerOptions.u());
        ad.a(parcel, 2, (Parcelable) markerOptions.getPosition(), i, false);
        ad.a(parcel, 3, markerOptions.getTitle(), false);
        ad.a(parcel, 4, markerOptions.getSnippet(), false);
        ad.a(parcel, 5, markerOptions.aY(), false);
        ad.a(parcel, 6, markerOptions.getAnchorU());
        ad.a(parcel, 7, markerOptions.getAnchorV());
        ad.a(parcel, 8, markerOptions.isDraggable());
        ad.a(parcel, 9, markerOptions.isVisible());
        ad.C(parcel, iD);
    }

    @Override
    public MarkerOptions createFromParcel(Parcel parcel) {
        float fI = 0.0f;
        boolean zC = false;
        IBinder iBinderM = null;
        int iC = ac.c(parcel);
        boolean zC2 = false;
        float fI2 = 0.0f;
        String strL = null;
        String strL2 = null;
        LatLng latLng = null;
        int iF = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    latLng = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    break;
                case 3:
                    strL2 = ac.l(parcel, iB);
                    break;
                case 4:
                    strL = ac.l(parcel, iB);
                    break;
                case 5:
                    iBinderM = ac.m(parcel, iB);
                    break;
                case 6:
                    fI2 = ac.i(parcel, iB);
                    break;
                case 7:
                    fI = ac.i(parcel, iB);
                    break;
                case 8:
                    zC2 = ac.c(parcel, iB);
                    break;
                case 9:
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
        return new MarkerOptions(iF, latLng, strL2, strL, iBinderM, fI2, fI, zC2, zC);
    }

    @Override
    public MarkerOptions[] newArray(int size) {
        return new MarkerOptions[size];
    }

}
