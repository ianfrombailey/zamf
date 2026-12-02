package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.maps.model.LatLngBounds;

public class db {
    public static void a(LatLngBounds latLngBounds, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, latLngBounds.u());
        ad.a(parcel, 2, (Parcelable) latLngBounds.southwest, i, false);
        ad.a(parcel, 3, (Parcelable) latLngBounds.northeast, i, false);
        ad.C(parcel, iD);
    }
}
