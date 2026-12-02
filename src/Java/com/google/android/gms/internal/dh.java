package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.maps.model.TileOverlayOptions;

public class dh {
    public static void a(TileOverlayOptions tileOverlayOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, tileOverlayOptions.u());
        ad.a(parcel, 2, tileOverlayOptions.ba(), false);
        ad.a(parcel, 3, tileOverlayOptions.isVisible());
        ad.a(parcel, 4, tileOverlayOptions.getZIndex());
        ad.C(parcel, iD);
    }
}
