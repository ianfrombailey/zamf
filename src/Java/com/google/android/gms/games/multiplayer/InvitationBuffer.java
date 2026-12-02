package com.google.android.gms.games.multiplayer;

import com.google.android.gms.internal.bw;
import com.google.android.gms.internal.k;
import com.google.android.gms.internal.m;

public final class InvitationBuffer extends m {
    public InvitationBuffer(k dataHolder) {
        super(dataHolder);
    }

    @Override
    protected Object a(int i, int i2) {
        return getEntry(i, i2);
    }

    protected Invitation getEntry(int rowIndex, int numChildren) {
        return new bw(this.O, rowIndex, numChildren);
    }

    @Override
    protected String getPrimaryDataMarkerColumn() {
        return "external_invitation_id";
    }
}
