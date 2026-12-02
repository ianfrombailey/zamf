package com.google.android.gms.internal;

import com.google.android.gms.games.multiplayer.realtime.Room;

public final class by extends m {
    public by(k kVar) {
        super(kVar);
    }

    @Override
    protected Object a(int i, int i2) {
        return b(i, i2);
    }

    protected Room b(int i, int i2) {
        return new bz(this.O, i, i2);
    }

    @Override
    protected String getPrimaryDataMarkerColumn() {
        return "external_match_id";
    }
}
