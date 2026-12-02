package com.sessionm.core;

import android.util.Log;
import com.sessionm.api.AchievementData;
import com.sessionm.json.JSONObject;
import java.util.Date;
import java.util.Locale;

public class AchievementImpl implements AchievementData {
    public static final String ACHEIVEMENT_DELIVERED_URL = "delivered_url";
    public static final String ACHIEVEMENT_AD = "ad";
    public static final String ACHIEVEMENT_DISPLAY = "display";
    public static final String ACHIEVEMENT_DISPLAY_CUSTOM = "custom";
    public static final String ACHIEVEMENT_DISTANCE = "distance";
    public static final String ACHIEVEMENT_EVENT_NAME = "event_name";
    public static final String ACHIEVEMENT_ICON_URL = "achievement_icon_url";
    public static final String ACHIEVEMENT_ID = "achievement_id";
    public static final String ACHIEVEMENT_LAST_EARNED_DATE = "last_earned_at";
    public static final String ACHIEVEMENT_NAME = "achievement_name";
    public static final String ACHIEVEMENT_NEXT_AD_URL = "next_ad_url";
    public static final String ACHIEVEMENT_NODISPLAY_CUSTOM = "nodisplay";
    public static final String ACHIEVEMENT_POINTS = "points";
    public static final String ACHIEVEMENT_PRELOAD_URL = "preload_url";
    public static final String ACHIEVEMENT_UNCLAIMED_COUNT = "unclaimed_count";
    public static final String ACHIEVEMENT_UNLOCKED_MESSAGE = "unlocked_message";
    public static final int DISTNACE_UNKNOWN = -1;
    public static final int UNCLAIMED_COUNT_UNKNOWN = -1;
    private String achievementId;
    private JSONObject achievementJSON;
    private String action;
    private String claimURL;
    private String deliveredURL;
    private int distance;
    private String iconURL;
    private boolean isCustomAchievement;
    private boolean isNewlyEarned;
    private boolean isNoDisplayAchievement;
    private Date lastEarnedDate;
    private int mPointValue;
    private String message;
    private String name;
    private String preloadURL;
    private AchievementState state;
    private int unclaimedCount;

    public enum AchievementState {
        UNEARNED,
        UNCLAIMED,
        PRESENTED,
        CLAIMED
    }

    public AchievementImpl(JSONObject jSONObject) {
        this.achievementId = jSONObject.getString("achievement_id");
        JSONObject jSONObject2 = jSONObject.getJSONObject("ad");
        if (jSONObject2 != null) {
            this.name = jSONObject2.getString("achievement_name");
            this.message = jSONObject2.getString("unlocked_message");
            if (this.message == null || this.message.equals("null")) {
                this.message = "Achievement Unlocked!";
            }
            this.mPointValue = jSONObject2.getInt("points");
            this.iconURL = jSONObject2.getString("achievement_icon_url");
        }
        this.isCustomAchievement = "custom".equals(jSONObject.getString("display"));
        this.isNoDisplayAchievement = "nodisplay".equals(jSONObject.getString("display"));
        this.distance = jSONObject.has("distance") ? jSONObject.getInt("distance") : -1;
        this.claimURL = jSONObject.getString("next_ad_url");
        this.deliveredURL = jSONObject.getString("delivered_url");
        this.unclaimedCount = jSONObject.getInt("unclaimed_count");
        this.action = jSONObject.getString("event_name");
        this.preloadURL = jSONObject.getString("preload_url");
        if (jSONObject.has("last_earned_at")) {
            this.lastEarnedDate = new Date(jSONObject.getInt("last_earned_at") * 1000);
        }
        this.achievementJSON = jSONObject;
        this.state = AchievementState.UNEARNED;
        AchievementState achievementState = (this.distance == 0 || this.unclaimedCount > 0) ? AchievementState.UNCLAIMED : AchievementState.UNEARNED;
        setNewlyEarned(this.distance == 0);
        setState(achievementState);
    }

    public String getAchievementId() {
        return this.achievementId;
    }

    @Override
    public String getName() {
        return this.name;
    }

    @Override
    public String getMessage() {
        return this.message;
    }

    @Override
    public int getMpointValue() {
        return this.mPointValue;
    }

    @Override
    public String getAchievementIconURL() {
        return this.iconURL;
    }

    public String getClaimURL() {
        return this.claimURL;
    }

    public void setClaimURL(String str) {
        this.claimURL = str;
    }

    public String getDeliveredURL() {
        return this.deliveredURL;
    }

    public void setDeliveredURL(String str) {
        this.deliveredURL = str;
    }

    JSONObject toJSONObject() {
        return this.achievementJSON;
    }

    public int getDistance() {
        return this.distance;
    }

    public int getUnclaimedCount() {
        return this.unclaimedCount;
    }

    public void decrementUnclaimedCount() {
        this.unclaimedCount--;
    }

    public synchronized String toString() {
        return String.format(Locale.US, "<Achievement id: %s name: %s distance: %d>", this.achievementId, this.name, Integer.valueOf(this.distance));
    }

    boolean decrementDistance(int i) {
        if (this.distance <= 0) {
            return false;
        }
        if (i > this.distance) {
            i = this.distance;
        }
        this.distance -= i;
        if (this.distance != 0) {
            return false;
        }
        setNewlyEarned(true);
        setState(AchievementState.UNCLAIMED);
        return true;
    }

    public AchievementState getState() {
        return this.state;
    }

    public void setState(AchievementState achievementState) {
        if (achievementState == null || !achievementState.equals(this.state)) {
            switch (achievementState) {
                case CLAIMED:
                    if (!AchievementState.PRESENTED.equals(this.state) && Log.isLoggable("SessionM.CA", 6)) {
                        Log.e("SessionM.CA", "Incorrect state transition. Cannot claim unpresented achievement.");
                    }
                    break;
                case UNCLAIMED:
                    if (((this.state == AchievementState.UNEARNED && this.distance > 0 && this.unclaimedCount <= 0) || ((this.state == AchievementState.CLAIMED || this.state == AchievementState.PRESENTED) && this.distance > 0 && !this.isNewlyEarned)) && Log.isLoggable("SessionM.CA", 6)) {
                        Log.e("SessionM.CA", "Incorrect state transition. Unclaimed achievements must be earned first.");
                    }
                    break;
                case PRESENTED:
                    if (!AchievementState.UNCLAIMED.equals(this.state) && Log.isLoggable("SessionM.CA", 6)) {
                        Log.e("SessionM.CA", "Incorrect state transition. Presented achievements must be earned before being presented.");
                    }
                    if (this.unclaimedCount > 0 && this.distance > 0) {
                        this.unclaimedCount = -1;
                    }
                    break;
                case UNEARNED:
                    if (Log.isLoggable("SessionM.CA", 6)) {
                        Log.e("SessionM.CA", "Incorrect state transition. Should never go back to unearned.");
                    }
                    break;
            }
            this.state = achievementState;
        }
    }

    public boolean isValid() {
        return this.achievementId != null && (this.isNoDisplayAchievement || this.isCustomAchievement || !(this.isCustomAchievement || this.preloadURL == null));
    }

    public String getPreloadURL() {
        return this.preloadURL;
    }

    @Override
    public String getAction() {
        return this.action;
    }

    @Override
    public boolean isCustom() {
        return this.isCustomAchievement;
    }

    public boolean isNewlyEarned() {
        return this.isNewlyEarned;
    }

    public void setNewlyEarned(boolean z) {
        this.isNewlyEarned = z;
    }

    @Override
    public Date lastEarnedDate() {
        return this.lastEarnedDate;
    }

    public boolean isNoDisplay() {
        return this.isNoDisplayAchievement;
    }
}
