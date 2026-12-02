package com.google.android.gms.internal;

import android.database.CharArrayBuffer;
import android.net.Uri;
import com.google.android.gms.games.Player;
import com.google.android.gms.games.achievement.Achievement;

public final class bh extends j implements Achievement {
    public bh(k kVar, int i) {
        super(kVar, i);
    }

    @Override
    public String getAchievementId() {
        return getString("external_achievement_id");
    }

    @Override
    public int getCurrentSteps() {
        n.a(getType() == 1);
        return getInteger("current_steps");
    }

    @Override
    public String getDescription() {
        return getString("description");
    }

    @Override
    public void getDescription(CharArrayBuffer dataOut) {
        a("description", dataOut);
    }

    @Override
    public String getFormattedCurrentSteps() {
        n.a(getType() == 1);
        return getString("formatted_current_steps");
    }

    @Override
    public void getFormattedCurrentSteps(CharArrayBuffer dataOut) {
        n.a(getType() == 1);
        a("formatted_current_steps", dataOut);
    }

    @Override
    public String getFormattedTotalSteps() {
        n.a(getType() == 1);
        return getString("formatted_total_steps");
    }

    @Override
    public void getFormattedTotalSteps(CharArrayBuffer dataOut) {
        n.a(getType() == 1);
        a("formatted_total_steps", dataOut);
    }

    @Override
    public long getLastUpdatedTimestamp() {
        return getLong("last_updated_timestamp");
    }

    @Override
    public String getName() {
        return getString("name");
    }

    @Override
    public void getName(CharArrayBuffer dataOut) {
        a("name", dataOut);
    }

    @Override
    public Player getPlayer() {
        return new bg(this.O, this.R);
    }

    @Override
    public Uri getRevealedImageUri() {
        return c("revealed_icon_image_uri");
    }

    @Override
    public int getState() {
        return getInteger("state");
    }

    @Override
    public int getTotalSteps() {
        n.a(getType() == 1);
        return getInteger("total_steps");
    }

    @Override
    public int getType() {
        return getInteger("type");
    }

    @Override
    public Uri getUnlockedImageUri() {
        return c("unlocked_icon_image_uri");
    }

    public String toString() {
        w.a aVarA = w.c(this).a("id", getAchievementId()).a("name", getName()).a("state", Integer.valueOf(getState())).a("type", Integer.valueOf(getType()));
        if (getType() == 1) {
            aVarA.a("steps", getCurrentSteps() + "/" + getTotalSteps());
        }
        return aVarA.toString();
    }
}
