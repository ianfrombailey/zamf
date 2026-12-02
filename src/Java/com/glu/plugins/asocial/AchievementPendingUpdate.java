package com.glu.plugins.asocial;

public class AchievementPendingUpdate {
    public String mAchievementID;
    public float mProgressPercent;

    AchievementPendingUpdate(String achievementID, float progressPercent) {
        this.mAchievementID = "";
        this.mProgressPercent = 0.0f;
        this.mAchievementID = achievementID;
        this.mProgressPercent = progressPercent;
    }
}
