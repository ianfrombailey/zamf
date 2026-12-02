package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.maps.model.Tile;

public class dg {
    public static void a(Tile tile, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, tile.u());
        ad.c(parcel, 2, tile.width);
        ad.c(parcel, 3, tile.height);
        ad.a(parcel, 4, tile.data, false);
        ad.C(parcel, iD);
    }
}
