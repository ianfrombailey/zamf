package com.google.android.gms.games.leaderboard;

import com.google.android.gms.internal.br;
import com.google.android.gms.internal.k;
import com.google.android.gms.internal.m;

public final class LeaderboardBuffer extends m {
    public LeaderboardBuffer(k dataHolder) {
        super(dataHolder);
    }

    @Override
    protected Object a(int i, int i2) {
        return getEntry(i, i2);
    }

    protected Leaderboard getEntry(int rowIndex, int numChildren) {
        return new br(this.O, rowIndex, numChildren);
    }

    @Override
    protected String getPrimaryDataMarkerColumn() {
        return "external_leaderboard_id";
    }
}
