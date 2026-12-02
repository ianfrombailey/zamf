package com.sessionm.api;

import java.util.Date;

public interface AchievementData {
    String getAchievementIconURL();

    String getAction();

    String getMessage();

    int getMpointValue();

    String getName();

    boolean isCustom();

    Date lastEarnedDate();
}
