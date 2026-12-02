package com.google.android.gms.internal;

import android.database.CharArrayBuffer;
import android.net.Uri;
import android.os.Parcel;
import com.google.android.gms.games.Player;
import com.google.android.gms.games.PlayerEntity;

public final class bg extends j implements Player {
    public bg(k kVar, int i) {
        super(kVar, i);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    @Override
    public boolean equals(Object obj) {
        return PlayerEntity.a(this, obj);
    }

    @Override
    public Player freeze() {
        return new PlayerEntity(this);
    }

    @Override
    public String getDisplayName() {
        return getString("profile_name");
    }

    @Override
    public void getDisplayName(CharArrayBuffer dataOut) {
        a("profile_name", dataOut);
    }

    @Override
    public Uri getHiResImageUri() {
        return c("profile_hi_res_image_uri");
    }

    @Override
    public Uri getIconImageUri() {
        return c("profile_icon_image_uri");
    }

    @Override
    public String getPlayerId() {
        return getString("external_player_id");
    }

    @Override
    public long getRetrievedTimestamp() {
        return getLong("last_updated");
    }

    @Override
    public boolean hasHiResImage() {
        return getHiResImageUri() != null;
    }

    @Override
    public boolean hasIconImage() {
        return getIconImageUri() != null;
    }

    @Override
    public int hashCode() {
        return PlayerEntity.a(this);
    }

    public String toString() {
        return PlayerEntity.b(this);
    }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        ((PlayerEntity) freeze()).writeToParcel(dest, flags);
    }
}
