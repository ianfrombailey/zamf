package com.google.android.gms.maps;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;
import com.google.android.gms.maps.model.CameraPosition;

public class GoogleMapOptionsCreator implements Parcelable.Creator<GoogleMapOptions> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(GoogleMapOptions googleMapOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, googleMapOptions.u());
        ad.a(parcel, 2, googleMapOptions.aG());
        ad.a(parcel, 3, googleMapOptions.aH());
        ad.c(parcel, 4, googleMapOptions.getMapType());
        ad.a(parcel, 5, (Parcelable) googleMapOptions.getCamera(), i, false);
        ad.a(parcel, 6, googleMapOptions.aI());
        ad.a(parcel, 7, googleMapOptions.aJ());
        ad.a(parcel, 8, googleMapOptions.aK());
        ad.a(parcel, 9, googleMapOptions.aL());
        ad.a(parcel, 10, googleMapOptions.aM());
        ad.a(parcel, 11, googleMapOptions.aN());
        ad.C(parcel, iD);
    }

    @Override
    public GoogleMapOptions createFromParcel(Parcel parcel) {
        byte bD = 0;
        int iC = ac.c(parcel);
        CameraPosition cameraPosition = null;
        byte bD2 = 0;
        byte bD3 = 0;
        byte bD4 = 0;
        byte bD5 = 0;
        byte bD6 = 0;
        int iF = 0;
        byte bD7 = 0;
        byte bD8 = 0;
        int iF2 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 2:
                    bD8 = ac.d(parcel, iB);
                    break;
                case 3:
                    bD7 = ac.d(parcel, iB);
                    break;
                case 4:
                    iF = ac.f(parcel, iB);
                    break;
                case 5:
                    cameraPosition = (CameraPosition) ac.a(parcel, iB, CameraPosition.CREATOR);
                    break;
                case 6:
                    bD6 = ac.d(parcel, iB);
                    break;
                case 7:
                    bD5 = ac.d(parcel, iB);
                    break;
                case 8:
                    bD4 = ac.d(parcel, iB);
                    break;
                case 9:
                    bD3 = ac.d(parcel, iB);
                    break;
                case 10:
                    bD2 = ac.d(parcel, iB);
                    break;
                case 11:
                    bD = ac.d(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new GoogleMapOptions(iF2, bD8, bD7, iF, cameraPosition, bD6, bD5, bD4, bD3, bD2, bD);
    }

    @Override
    public GoogleMapOptions[] newArray(int size) {
        return new GoogleMapOptions[size];
    }

}
