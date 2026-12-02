package com.google.android.gms.internal;

import android.database.CharArrayBuffer;
import android.net.Uri;
import android.os.Parcel;
import com.google.android.gms.games.Player;
import com.google.android.gms.games.multiplayer.Participant;
import com.google.android.gms.games.multiplayer.ParticipantEntity;

public final class bx extends j implements Participant {
    private final bg dQ;

    public bx(k kVar, int i) {
        super(kVar, i);
        this.dQ = new bg(kVar, i);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    @Override
    public boolean equals(Object obj) {
        return ParticipantEntity.a(this, obj);
    }

    @Override
    public Participant freeze() {
        return new ParticipantEntity(this);
    }

    @Override
    public String getClientAddress() {
        return getString("client_address");
    }

    @Override
    public String getDisplayName() {
        return d("external_player_id") ? getString("default_display_name") : this.dQ.getDisplayName();
    }

    @Override
    public void getDisplayName(CharArrayBuffer dataOut) {
        if (d("external_player_id")) {
            a("default_display_name", dataOut);
        } else {
            this.dQ.getDisplayName(dataOut);
        }
    }

    @Override
    public Uri getHiResImageUri() {
        if (d("external_player_id")) {
            return null;
        }
        return this.dQ.getHiResImageUri();
    }

    @Override
    public Uri getIconImageUri() {
        return d("external_player_id") ? c("default_display_image_uri") : this.dQ.getIconImageUri();
    }

    @Override
    public String getParticipantId() {
        return getString("external_participant_id");
    }

    @Override
    public Player getPlayer() {
        if (d("external_player_id")) {
            return null;
        }
        return this.dQ;
    }

    @Override
    public int getStatus() {
        return getInteger("player_status");
    }

    @Override
    public int hashCode() {
        return ParticipantEntity.a(this);
    }

    @Override
    public boolean isConnectedToRoom() {
        return getInteger("connected") > 0;
    }

    public String toString() {
        return ParticipantEntity.b(this);
    }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        ((ParticipantEntity) freeze()).writeToParcel(dest, flags);
    }
}
