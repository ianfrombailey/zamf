package com.sessionm.unity;

import android.util.Log;
import android.view.Menu;
import com.sessionm.api.AchievementData;
import com.sessionm.api.SessionM;
import com.unity3d.player.UnityPlayerNativeActivity;

public class BaseNativeActivity extends UnityPlayerNativeActivity {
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
