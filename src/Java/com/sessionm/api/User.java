package com.sessionm.api;

public interface User {
    int getPointBalance();

    int getUnclaimedAchievementCount();

    int getUnclaimedAchievementValue();

    Object getValueForKey(String str);

    boolean isOptedOut();

    void setOptedOut(boolean z);
}
