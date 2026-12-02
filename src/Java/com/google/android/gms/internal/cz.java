package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.maps.model.CircleOptions;

public class cz {
    public static void a(CircleOptions circleOptions, Parcel parcel, int i) {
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
}
