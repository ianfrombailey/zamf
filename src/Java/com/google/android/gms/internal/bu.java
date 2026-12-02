package com.google.android.gms.internal;

import android.database.CharArrayBuffer;
import android.net.Uri;
import com.google.android.gms.games.Player;
import com.google.android.gms.games.leaderboard.LeaderboardScore;

public final class bu extends j implements LeaderboardScore {
    private final bg dA;

    public bu(k kVar, int i) {
        super(kVar, i);
        this.dA = new bg(kVar, i);
    }

    public LeaderboardScore as() {
        return new bt(this);
    }

    @Override
    public boolean equals(Object obj) {
        return bt.a(this, obj);
    }

    @Override
    public Object freeze() {
        return as();
    }

    @Override
    public String getDisplayRank() {
        return getString("display_rank");
    }

    @Override
    public void getDisplayRank(CharArrayBuffer dataOut) {
        a("display_rank", dataOut);
    }

    @Override
    public String getDisplayScore() {
        return getString("display_score");
    }

    @Override
    public void getDisplayScore(CharArrayBuffer dataOut) {
        a("display_score", dataOut);
    }

    @Override
    public long getRank() {
        return getLong("rank");
    }

    @Override
    public long getRawScore() {
        return getLong("raw_score");
    }

    @Override
    public Player getScoreHolder() {
        if (d("external_player_id")) {
            return null;
        }
        return this.dA;
    }

    @Override
    public String getScoreHolderDisplayName() {
        return d("external_player_id") ? getString("default_display_name") : this.dA.getDisplayName();
    }

    @Override
    public void getScoreHolderDisplayName(CharArrayBuffer dataOut) {
        if (d("external_player_id")) {
            a("default_display_name", dataOut);
        } else {
            this.dA.getDisplayName(dataOut);
        }
    }

    @Override
    public Uri getScoreHolderHiResImageUri() {
        if (d("external_player_id")) {
            return null;
        }
        return this.dA.getHiResImageUri();
    }

    @Override
    public Uri getScoreHolderIconImageUri() {
        return d("external_player_id") ? c("default_display_image_uri") : this.dA.getIconImageUri();
    }

    @Override
    public long getTimestampMillis() {
        return getLong("achieved_timestamp");
    }

    @Override
    public int hashCode() {
        return bt.a(this);
    }

    public String toString() {
        return bt.b(this);
    }
}
