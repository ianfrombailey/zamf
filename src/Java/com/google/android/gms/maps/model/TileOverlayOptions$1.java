package com.google.android.gms.maps.model;

import android.os.IBinder;
import android.os.Parcel;
import android.os.RemoteException;
import com.google.android.gms.internal.ae;
import com.google.android.gms.internal.cx;
import com.google.android.gms.internal.dh;
import com.google.android.gms.internal.dp;

// anonymous class of TileOverlayOptions, written out because proguard renamed its fields.
class TileOverlayOptions$1 implements TileProvider {
    final TileOverlayOptions gy;

    TileOverlayOptions$1(TileOverlayOptions gy) {
        this.gy = gy;
        this.gx = TileOverlayOptions.a(this.gy);
    }

    private final dp gx;

    @Override
    public Tile getTile(int x, int y, int zoom) {
        try {
            return this.gx.getTile(x, y, zoom);
        } catch (RemoteException e) {
            return null;
        }
    }
}
