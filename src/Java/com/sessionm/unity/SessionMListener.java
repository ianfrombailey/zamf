package com.sessionm.unity;

import android.util.Log;
import android.widget.FrameLayout;
import com.sessionm.api.AchievementData;
import com.sessionm.api.SessionListener;
import com.sessionm.api.SessionM;
import com.sessionm.api.User;
import com.sessionm.api.ext.ActivityListener;
import com.sessionm.core.AchievementImpl;
import com.sessionm.core.UserImpl;
import com.sessionm.json.JSONObject;
import com.unity3d.player.UnityPlayer;
import java.util.Locale;
import java.util.Map;

public class SessionMListener implements SessionListener, ActivityListener {
    private static final String TAG = "SessionM.Unity";
    private static SessionMListener instance;
    private static final SessionM sessionM = SessionM.getInstance();
    private String callbackGameObjectName;
    private String presentedActivityType;

    public static synchronized SessionMListener getInstance() {
        if (instance == null) {
            instance = new SessionMListener();
            sessionM.setActivityListener(instance);
            sessionM.setSessionListener(instance);
        }
        return instance;
    }

    public final void setCallbackGameObjectName(String str) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", "Callback game object name: " + str);
        }
        this.callbackGameObjectName = str;
    }

    private String getCurrentUnityActivityType() {
        String type = "0";
        SessionM.ActivityType activityType = sessionM.getCurrentActivity().getActivityType();
        String result = type;
        if (activityType != null) {
            switch (activityType) {
                case ACHIEVEMENT:
                    result = "1";
                    break;
                case PORTAL:
                    result = "2";
                    break;
                case INTRODUCTION:
                    result = "3";
                    break;
                default:
                    result = type;
                    break;
            }
        }
        return result;
    }

    private String getCurrentUnitySessionState() {
        switch (sessionM.getSessionState()) {
            case STOPPED:
                return "0";
            case STARTED_ONLINE:
                return "1";
            case STARTED_OFFLINE:
                return "2";
            default:
                return "0";
        }
    }

    @Override
    public void onPresented(SessionM sessionM2) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onPresented()");
        }
        this.presentedActivityType = getCurrentUnityActivityType();
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandlePresentedActivityMessage", this.presentedActivityType);
        }
    }

    @Override
    public void onDismissed(SessionM sessionM2) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onDismissed()");
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleDismissedActivityMessage", this.presentedActivityType);
        }
        this.presentedActivityType = null;
    }

    @Override
    public void onUnavailable(SessionM sessionM2) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onActivityUnavailable()");
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleActivityUnavailableMessage", getCurrentUnityActivityType());
        }
    }

    @Override
    public void onSessionStateChanged(SessionM sessionM2, SessionM.State state) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onSessionStateChanged(): " + state);
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleStateTransitionMessage", getCurrentUnitySessionState());
        }
    }

    @Override
    public void onSessionFailed(SessionM sessionM2, int i) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onSessionFailed(): " + i);
        }
        if (this.callbackGameObjectName != null) {
            String strValueOf = String.valueOf(i);
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleSessionFailedMessage", String.format(Locale.US, "%d:%s%d:%s", Integer.valueOf(strValueOf.length()), strValueOf, Integer.valueOf("Session error".length()), "Session error"));
        }
    }

    @Override
    public void onUserUpdated(SessionM sessionM2, User user) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onUserUpdated(): " + user);
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleUserInfoChangedMessage", ((UserImpl) user).toJSON());
        }
    }

    @Override
    public boolean shouldAutopresentActivity(SessionM sessionM2) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".shouldAutopresentActivity()");
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleActivityAvailableMessage", "1");
            return false;
        }
        return false;
    }

    @Override
    public void onUserAction(SessionM sessionM2, com.sessionm.api.ActivityListener.UserAction userAction, Map<String, String> map) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onUserAction(): " + userAction.getCode() + ", data: " + map);
        }
        JSONObject jSONObjectCreate = JSONObject.create();
        jSONObjectCreate.put("userAction", userAction.getCode());
        if (map != null) {
            JSONObject jSONObjectCreate2 = JSONObject.create();
            for (Map.Entry<String, String> entry : map.entrySet()) {
                jSONObjectCreate2.put(entry.getKey(), entry.getValue());
            }
            jSONObjectCreate.put("data", jSONObjectCreate2);
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleUserActionMessage", jSONObjectCreate.toString());
        }
    }

    @Override
    public FrameLayout viewGroupForActivity(SessionM sessionM2) {
        return null;
    }

    @Override
    public void onUnclaimedAchievement(SessionM sessionM2, AchievementData achievementData) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onUnclaimedAchievement(): " + achievementData);
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleUpdatedUnclaimedAchievementMessage", getAchievementJSON(achievementData));
        }
    }

    @Override
    public void onPrepared(SessionM sessionM2) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onPrepared()");
        }
        if (this.callbackGameObjectName != null) {
            UnityPlayer.UnitySendMessage(this.callbackGameObjectName, "_sessionM_HandleOnPreparedMessage", "1");
        }
    }

    static String getAchievementJSON(AchievementData achievementData) {
        JSONObject jSONObjectCreate = JSONObject.create();
        jSONObjectCreate.put("name", achievementData.getName());
        jSONObjectCreate.put("message", achievementData.getMessage());
        jSONObjectCreate.put("mpointValue", achievementData.getMpointValue());
        jSONObjectCreate.put("identifier", ((AchievementImpl) achievementData).getAchievementId());
        jSONObjectCreate.put("isCustom", achievementData.isCustom());
        return jSONObjectCreate.toString();
    }
}
