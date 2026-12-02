package com.google.android.gms.games.multiplayer;

import com.google.android.gms.common.data.DataBuffer;
import com.google.android.gms.internal.bx;

public final class ParticipantBuffer extends DataBuffer<Participant> {
    // the dex has no constructor (proguard dropped it), javac needs one.
    private ParticipantBuffer(com.google.android.gms.internal.k dataHolder) {
        super(dataHolder);
    }

    @Override
    public Participant get(int position) {
        return new bx(this.O, position);
    }

}
