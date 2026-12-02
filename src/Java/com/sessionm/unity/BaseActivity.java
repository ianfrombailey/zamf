package com.sessionm.unity;

import android.util.Log;
import android.view.Menu;
import com.sessionm.api.AchievementActivity;
import com.sessionm.api.AchievementActivityIllegalStateException;
import com.sessionm.api.AchievementData;
import com.sessionm.api.Activity;
import com.sessionm.api.SessionM;
import com.sessionm.core.AchievementImpl;
import com.sessionm.core.Config;
import com.sessionm.core.Session;
import com.unity3d.player.UnityPlayerActivity;

public class BaseActivity extends UnityPlayerActivity {
    private static final String TAG = "SessionM.Unity";
    private final SessionM sessionM = SessionM.getInstance();

    public static final void setCallbackGameObjectName(String str) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", "Callback game object name: " + str);
        }
        SessionMListener.getInstance().setCallbackGameObjectName(str);
    }

    public void presentActivity(SessionM.ActivityType activityType) {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", "Present activity: " + activityType);
        }
        this.sessionM.presentActivity(activityType, new Object[0]);
    }

    public void stopSession() {
        Session.getSession().stopSession();
    }

    public boolean isActivityAvailable(SessionM.ActivityType activityType) {
        if (this.sessionM.getSessionState() == SessionM.State.STARTED_ONLINE) {
            return (activityType == SessionM.ActivityType.ACHIEVEMENT && this.sessionM.getUnclaimedAchievement() == null) ? false : true;
        }
        return false;
    }

    public int getUnclaimedAchievementCount() {
        return this.sessionM.getUser().getUnclaimedAchievementCount();
    }

    public String getUnclaimedAchievementJSON() {
        AchievementData unclaimedAchievement = this.sessionM.getUnclaimedAchievement();
        if (unclaimedAchievement == null) {
            return null;
        }
        return SessionMListener.getAchievementJSON(unclaimedAchievement);
    }

    public void notifyCustomAchievementPresented(String str) {
        AchievementImpl achievement = Session.getSession().getUser().getAchievement(str);
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".notifyCustomAchievementPresented(), id: " + str + ", achievement: " + achievement);
        }
        if (achievement == null) {
            Log.e("SessionM.Unity", this + ".notifyCustomAchievementPresented(): Null achievement");
            return;
        }
        try {
            new AchievementActivity(achievement).notifyPresented();
        } catch (AchievementActivityIllegalStateException e) {
            Log.e("SessionM.Unity", this + ".notifyCustomAchievementPresented()", e);
        }
    }

    public void notifyCustomAchievementCancelled() {
        Activity currentActivity = this.sessionM.getCurrentActivity();
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".notifyCustomAchievementCancelled(), activity: " + currentActivity);
        }
        if (currentActivity instanceof AchievementActivity) {
            try {
                ((AchievementActivity) currentActivity).notifyDismissed(AchievementActivity.AchievementDismissType.CANCELLED);
            } catch (AchievementActivityIllegalStateException e) {
                Log.e("SessionM.Unity", this + ".notifyCustomAchievementCancelled()", e);
            }
        }
    }

    public void notifyCustomAchievementClaimed() {
        Activity currentActivity = this.sessionM.getCurrentActivity();
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".notifyCustomAchievementClaimed(), activity: " + currentActivity);
        }
        if (currentActivity instanceof AchievementActivity) {
            try {
                ((AchievementActivity) currentActivity).notifyDismissed(AchievementActivity.AchievementDismissType.CLAIMED);
            } catch (AchievementActivityIllegalStateException e) {
                Log.e("SessionM.Unity", this + ".notifyCustomAchievementClaimed()", e);
            }
        }
    }

    public void setServerUrls(String str) {
        Config config = Config.getInstance();
        if (str.equalsIgnoreCase("Staging")) {
            config.setServerType(Config.ServerType.STAGING, new String[0]);
        } else if (str.equalsIgnoreCase("Production")) {
            config.setServerType(Config.ServerType.PRODUCTION, new String[0]);
        }
    }

    protected void onStart() {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onStart()");
        }
        super.onStart();
        this.sessionM.onActivityStart(this);
    }

    protected void onRestart() {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onRestart()");
        }
        super.onRestart();
    }

    protected void onResume() {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onResume()");
        }
        super.onResume();
        this.sessionM.onActivityResume(this);
    }

    protected void onPause() {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onPause()");
        }
        this.sessionM.onActivityPause(this);
        super.onPause();
    }

    protected void onStop() {
        if (Log.isLoggable("SessionM.Unity", 3)) {
            Log.d("SessionM.Unity", this + ".onStop()");
        }
        super.onStop();
        this.sessionM.onActivityStop(this);
    }

    public boolean onPrepareOptionsMenu(Menu menu) {
        this.sessionM.dismissActivity();
        return super.onPrepareOptionsMenu(menu);
    }
}
