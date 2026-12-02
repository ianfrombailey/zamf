package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.maps.model.VisibleRegion;

public class di {
    public static void a(VisibleRegion visibleRegion, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, visibleRegion.u());
        ad.a(parcel, 2, (Parcelable) visibleRegion.nearLeft, i, false);
        ad.a(parcel, 3, (Parcelable) visibleRegion.nearRight, i, false);
        ad.a(parcel, 4, (Parcelable) visibleRegion.farLeft, i, false);
        ad.a(parcel, 5, (Parcelable) visibleRegion.farRight, i, false);
        ad.a(parcel, 6, (Parcelable) visibleRegion.latLngBounds, i, false);
        ad.C(parcel, iD);
    }
}
