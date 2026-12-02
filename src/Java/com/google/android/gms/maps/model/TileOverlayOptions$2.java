package com.google.android.gms.maps.model;

import android.os.IBinder;
import android.os.Parcel;
import android.os.RemoteException;
import com.google.android.gms.internal.ae;
import com.google.android.gms.internal.cx;
import com.google.android.gms.internal.dh;
import com.google.android.gms.internal.dp;

// anonymous class of TileOverlayOptions, written out because proguard renamed its fields.
class TileOverlayOptions$2 extends dp.a {
    final TileOverlayOptions gy;
    final TileProvider gz;

    TileOverlayOptions$2(TileOverlayOptions gy, TileProvider gz) {
        this.gy = gy;
        this.gz = gz;
    }

    @Override
    public Tile getTile(int x, int y, int zoom) {
        return this.gz.getTile(x, y, zoom);
    }
}
