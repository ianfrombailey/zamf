package com.google.android.gms.location;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class LocationRequestCreator implements Parcelable.Creator<LocationRequest> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(LocationRequest locationRequest, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, locationRequest.mPriority);
        ad.c(parcel, 1000, locationRequest.T);
        ad.a(parcel, 2, locationRequest.ez);
        ad.a(parcel, 3, locationRequest.eA);
        ad.a(parcel, 4, locationRequest.eB);
        ad.a(parcel, 5, locationRequest.eu);
        ad.c(parcel, 6, locationRequest.eC);
        ad.a(parcel, 7, locationRequest.eD);
        ad.C(parcel, iD);
    }

    @Override
    public LocationRequest createFromParcel(Parcel parcel) {
        LocationRequest locationRequest = new LocationRequest();
        int iC = ac.c(parcel);
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    locationRequest.mPriority = ac.f(parcel, iB);
                    break;
                case 2:
                    locationRequest.ez = ac.g(parcel, iB);
                    break;
                case 3:
                    locationRequest.eA = ac.g(parcel, iB);
                    break;
                case 4:
                    locationRequest.eB = ac.c(parcel, iB);
                    break;
                case 5:
                    locationRequest.eu = ac.g(parcel, iB);
                    break;
                case 6:
                    locationRequest.eC = ac.f(parcel, iB);
                    break;
                case 7:
                    locationRequest.eD = ac.i(parcel, iB);
                    break;
                case 1000:
                    locationRequest.T = ac.f(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return locationRequest;
    }

    @Override
    public LocationRequest[] newArray(int size) {
        return new LocationRequest[size];
    }

}
