package com.sessionm.api;

import android.os.Bundle;
import android.util.Log;
import android.view.Menu;
import android.widget.FrameLayout;
import java.util.Map;

public abstract class BaseActivity extends android.app.Activity implements ActivityListener, SessionListener {
    private static final String TAG = "SessionM.BaseActivity";

    @Override
    protected void onCreate(Bundle bundle) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onCreate()");
        }
        super.onCreate(bundle);
    }

    @Override
    protected void onStart() {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onStart()");
        }
        super.onStart();
        SessionM.getInstance().onActivityStart(this);
    }

    @Override
    protected void onRestart() {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onRestart()");
        }
        super.onRestart();
    }

    @Override
    protected void onResume() {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onResume()");
        }
        super.onResume();
        SessionM.getInstance().onActivityResume(this);
    }

    @Override
    protected void onPause() {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onPause()");
        }
        SessionM.getInstance().onActivityPause(this);
        super.onPause();
    }

    @Override
    protected void onStop() {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onStop()");
        }
        super.onStop();
        SessionM.getInstance().onActivityStop(this);
    }

    @Override
    protected void onDestroy() {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onDestroy()");
        }
        super.onDestroy();
    }

    @Override
    public boolean onPrepareOptionsMenu(Menu menu) {
        SessionM sessionM = SessionM.getInstance();
        Activity currentActivity = sessionM.getCurrentActivity();
        if (currentActivity != null && !currentActivity.isAndroidActivity()) {
            sessionM.dismissActivity();
        }
        return super.onPrepareOptionsMenu(menu);
    }

    @Override
    public void onPresented(SessionM sessionM) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onPresented()");
        }
    }

    @Override
    public void onDismissed(SessionM sessionM) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onDismissed()");
        }
    }

    @Override
    public void onUnavailable(SessionM sessionM) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onActivityUnavailable()");
        }
    }

    @Override
    public boolean shouldAutopresentActivity(SessionM sessionM) {
        boolean zIsAutopresentMode = sessionM.isAutopresentMode();
        ActivityListener activityListener = sessionM.getActivityListener();
        if (activityListener != null && activityListener != this) {
            try {
                zIsAutopresentMode = activityListener.shouldAutopresentActivity(sessionM);
            } catch (Throwable th) {
                if (Log.isLoggable("SessionM.BaseActivity", 6)) {
                    Log.e("SessionM.BaseActivity", this + ".shouldAutopresentActivity()", th);
                }
            }
        }
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".shouldAutopresentActivity(): " + zIsAutopresentMode);
        }
        return zIsAutopresentMode;
    }

    @Override
    public FrameLayout viewGroupForActivity(SessionM sessionM) {
        return null;
    }

    @Override
    public void onUserAction(SessionM sessionM, ActivityListener.UserAction userAction, Map<String, String> map) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onUserAction(): " + userAction);
        }
    }

    public void onSessionStarted(SessionM sessionM) {
    }

    @Override
    public void onSessionStateChanged(SessionM sessionM, SessionM.State state) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onSessionStateChanged(): " + state);
        }
    }

    @Override
    public void onSessionFailed(SessionM sessionM, int i) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onSessionFailed(): " + i);
        }
    }

    @Override
    public void onUserUpdated(SessionM sessionM, User user) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".onUserUpdated(): " + user);
        }
    }

    protected void logAction(String str) {
        if (Log.isLoggable("SessionM.BaseActivity", 3)) {
            Log.d("SessionM.BaseActivity", this + ".logAction(): " + str);
        }
        SessionM.getInstance().logAction(str);
    }

    @Override
    public void onUnclaimedAchievement(SessionM sessionM, AchievementData achievementData) {
    }
}
