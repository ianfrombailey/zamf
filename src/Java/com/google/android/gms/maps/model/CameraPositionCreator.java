package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class CameraPositionCreator implements Parcelable.Creator<CameraPosition> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(CameraPosition cameraPosition, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, cameraPosition.u());
        ad.a(parcel, 2, (Parcelable) cameraPosition.target, i, false);
        ad.a(parcel, 3, cameraPosition.zoom);
        ad.a(parcel, 4, cameraPosition.tilt);
        ad.a(parcel, 5, cameraPosition.bearing);
        ad.C(parcel, iD);
    }

    @Override
    public CameraPosition createFromParcel(Parcel parcel) {
        float fI = 0.0f;
        int iC = ac.c(parcel);
        int iF = 0;
        LatLng latLng = null;
        float fI2 = 0.0f;
        float fI3 = 0.0f;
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
                    fI3 = ac.i(parcel, iB);
                    break;
                case 4:
                    fI2 = ac.i(parcel, iB);
                    break;
                case 5:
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
        return new CameraPosition(iF, latLng, fI3, fI2, fI);
    }

    @Override
    public CameraPosition[] newArray(int size) {
        return new CameraPosition[size];
    }

}
