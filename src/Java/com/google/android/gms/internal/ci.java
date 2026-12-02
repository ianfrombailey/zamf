package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.maps.GoogleMapOptions;

public class ci {
    public static void a(GoogleMapOptions googleMapOptions, Parcel parcel, int i) {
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
}
