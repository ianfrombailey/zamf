package com.google.android.gms.internal;

import android.database.CharArrayBuffer;
import android.net.Uri;
import com.google.android.gms.games.leaderboard.Leaderboard;
import com.google.android.gms.games.leaderboard.LeaderboardVariant;
import java.util.ArrayList;

public final class br extends j implements Leaderboard {

    private final int f2do;

    public br(k kVar, int i, int i2) {
        super(kVar, i);
        this.f2do = i2;
    }

    @Override
    public String getDisplayName() {
        return getString("name");
    }

    @Override
    public void getDisplayName(CharArrayBuffer dataOut) {
        a("name", dataOut);
    }

    @Override
    public Uri getIconImageUri() {
        return c("board_icon_image_uri");
    }

    @Override
    public String getLeaderboardId() {
        return getString("external_leaderboard_id");
    }

    @Override
    public int getScoreOrder() {
        return getInteger("score_order");
    }

    @Override
    public ArrayList<LeaderboardVariant> getVariants() {
        ArrayList<LeaderboardVariant> arrayList = new ArrayList<>(this.f2do);
        for (int i = 0; i < this.f2do; i++) {
            arrayList.add(new bv(this.O, this.R + i));
        }
        return arrayList;
    }

    public String toString() {
        return w.c(this).a("ID", getLeaderboardId()).a("DisplayName", getDisplayName()).a("IconImageURI", getIconImageUri()).a("ScoreOrder", Integer.valueOf(getScoreOrder())).toString();
    }
}
