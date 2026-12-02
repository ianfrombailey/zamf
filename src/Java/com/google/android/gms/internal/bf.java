package com.google.android.gms.internal;

import android.database.CharArrayBuffer;
import android.net.Uri;
import android.os.Parcel;
import com.google.android.gms.games.Game;
import com.google.android.gms.games.GameEntity;

public final class bf extends j implements Game {
    public bf(k kVar, int i) {
        super(kVar, i);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    @Override
    public boolean equals(Object obj) {
        return GameEntity.a(this, obj);
    }

    @Override
    public Game freeze() {
        return new GameEntity(this);
    }

    @Override
    public int getAchievementTotalCount() {
        return getInteger("achievement_total_count");
    }

    @Override
    public String getApplicationId() {
        return getString("external_game_id");
    }

    @Override
    public String getDescription() {
        return getString("game_description");
    }

    @Override
    public void getDescription(CharArrayBuffer dataOut) {
        a("game_description", dataOut);
    }

    @Override
    public String getDeveloperName() {
        return getString("developer_name");
    }

    @Override
    public void getDeveloperName(CharArrayBuffer dataOut) {
        a("developer_name", dataOut);
    }

    @Override
    public String getDisplayName() {
        return getString("display_name");
    }

    @Override
    public void getDisplayName(CharArrayBuffer dataOut) {
        a("display_name", dataOut);
    }

    @Override
    public Uri getFeaturedImageUri() {
        return c("featured_image_uri");
    }

    @Override
    public int getGameplayAclStatus() {
        return getInteger("gameplay_acl_status");
    }

    @Override
    public Uri getHiResImageUri() {
        return c("game_hi_res_image_uri");
    }

    @Override
    public Uri getIconImageUri() {
        return c("game_icon_image_uri");
    }

    @Override
    public String getInstancePackageName() {
        return getString("package_name");
    }

    @Override
    public int getLeaderboardCount() {
        return getInteger("leaderboard_count");
    }

    @Override
    public String getPrimaryCategory() {
        return getString("primary_category");
    }

    @Override
    public String getSecondaryCategory() {
        return getString("secondary_category");
    }

    @Override
    public int hashCode() {
        return GameEntity.a(this);
    }

    @Override
    public boolean isInstanceInstalled() {
        return getInteger("installed") > 0;
    }

    @Override
    public boolean isPlayEnabledGame() {
        return getBoolean("play_enabled_game");
    }

    public String toString() {
        return GameEntity.b(this);
    }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        ((GameEntity) freeze()).writeToParcel(dest, flags);
    }
}
