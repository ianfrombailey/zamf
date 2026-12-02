package com.glu.plugins.aads.sessionm;

import com.sessionm.api.AchievementData;

public class AchievementInfo {
    private final AchievementData achievement;

    public AchievementInfo(AchievementData achievement) {
        this.achievement = achievement;
    }

    public String getAction() {
        return this.achievement.getAction();
    }

    public String getMessage() {
        return this.achievement.getMessage();
    }

    public String getName() {
        return this.achievement.getName();
    }

    public boolean isCustom() {
        return this.achievement.isCustom();
    }

    public int getMPointValue() {
        return this.achievement.getMpointValue();
    }
}
