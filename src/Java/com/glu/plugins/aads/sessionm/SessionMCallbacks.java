package com.glu.plugins.aads.sessionm;

public interface SessionMCallbacks {
    void onActivityStatusChanged(int i);

    void onSessionFailed(int i);

    void onSessionStatusChanged(int i);

    void onUnclaimedAchievementReceived(AchievementInfo achievementInfo);
}
