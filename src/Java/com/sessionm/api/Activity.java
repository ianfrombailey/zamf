package com.sessionm.api;

public class Activity {
    private SessionM.ActivityType type;

    public Activity(SessionM.ActivityType activityType) {
        this.type = activityType;
    }

    public final SessionM.ActivityType getActivityType() {
        return this.type;
    }

    public boolean isAndroidActivity() {
        return this.type == SessionM.ActivityType.INTRODUCTION || this.type == SessionM.ActivityType.PORTAL;
    }
}
