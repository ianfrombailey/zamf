package com.google.android.gms.maps.model;

import android.os.IBinder;
import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class GroundOverlayOptionsCreator implements Parcelable.Creator<GroundOverlayOptions> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(GroundOverlayOptions groundOverlayOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, groundOverlayOptions.u());
        ad.a(parcel, 2, groundOverlayOptions.aX(), false);
        ad.a(parcel, 3, (Parcelable) groundOverlayOptions.getLocation(), i, false);
        ad.a(parcel, 4, groundOverlayOptions.getWidth());
        ad.a(parcel, 5, groundOverlayOptions.getHeight());
        ad.a(parcel, 6, (Parcelable) groundOverlayOptions.getBounds(), i, false);
        ad.a(parcel, 7, groundOverlayOptions.getBearing());
        ad.a(parcel, 8, groundOverlayOptions.getZIndex());
        ad.a(parcel, 9, groundOverlayOptions.isVisible());
        ad.a(parcel, 10, groundOverlayOptions.getTransparency());
        ad.a(parcel, 11, groundOverlayOptions.getAnchorU());
        ad.a(parcel, 12, groundOverlayOptions.getAnchorV());
        ad.C(parcel, iD);
    }

    @Override
    public GroundOverlayOptions createFromParcel(Parcel parcel) {
        int iC = ac.c(parcel);
        int iF = 0;
        IBinder iBinderM = null;
        LatLng latLng = null;
        float fI = 0.0f;
        float fI2 = 0.0f;
        LatLngBounds latLngBounds = null;
        float fI3 = 0.0f;
        float fI4 = 0.0f;
        boolean zC = false;
        float fI5 = 0.0f;
        float fI6 = 0.0f;
        float fI7 = 0.0f;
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
                    latLng = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    break;
                case 4:
                    fI = ac.i(parcel, iB);
                    break;
                case 5:
                    fI2 = ac.i(parcel, iB);
                    break;
                case 6:
                    latLngBounds = (LatLngBounds) ac.a(parcel, iB, LatLngBounds.CREATOR);
                    break;
                case 7:
                    fI3 = ac.i(parcel, iB);
                    break;
                case 8:
                    fI4 = ac.i(parcel, iB);
                    break;
                case 9:
                    zC = ac.c(parcel, iB);
                    break;
                case 10:
                    fI5 = ac.i(parcel, iB);
                    break;
                case 11:
                    fI6 = ac.i(parcel, iB);
                    break;
                case 12:
                    fI7 = ac.i(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new GroundOverlayOptions(iF, iBinderM, latLng, fI, fI2, latLngBounds, fI3, fI4, zC, fI5, fI6, fI7);
    }

    @Override
    public GroundOverlayOptions[] newArray(int size) {
        return new GroundOverlayOptions[size];
    }

}
