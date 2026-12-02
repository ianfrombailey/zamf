package com.sessionm.api;

public interface SessionListener {
    public static final int INVALID_APP_ID = 5;
    public static final int NETWORK_ERROR = 0;
    public static final int SERVICE_UNAVAILABLE = 4;
    public static final int SESSION_REFUSED = 2;
    public static final int UNSUPPORTED_PLATFORM = 5;
    public static final int USER_INELIGIBLE = 3;

    void onSessionFailed(SessionM sessionM, int i);

    void onSessionStateChanged(SessionM sessionM, SessionM.State state);

    void onUnclaimedAchievement(SessionM sessionM, AchievementData achievementData);

    void onUserUpdated(SessionM sessionM, User user);
}
