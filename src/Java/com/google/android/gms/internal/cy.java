package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.maps.model.CameraPosition;

public class cy {
    public static void a(CameraPosition cameraPosition, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, cameraPosition.u());
        ad.a(parcel, 2, (Parcelable) cameraPosition.target, i, false);
        ad.a(parcel, 3, cameraPosition.zoom);
        ad.a(parcel, 4, cameraPosition.tilt);
        ad.a(parcel, 5, cameraPosition.bearing);
        ad.C(parcel, iD);
    }
}
