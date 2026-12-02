package com.sessionm.api;

import android.content.Context;
import android.os.Handler;
import android.util.Log;
import com.sessionm.core.Session;
import com.sessionm.ui.ActivityController;
import java.util.Map;

public class SessionM {
    public static final String TAG = "SessionM";
    protected static SessionM instance;
    private ActivityListener activityListener;
    private SessionListener sessionListener;

    public enum ActivityType {
        PORTAL,
        INTRODUCTION,
        ACHIEVEMENT
    }

    public enum State {
        STOPPED,
        STARTING,
        STARTED_ONLINE,
        STARTED_OFFLINE,
        STOPPING;

        public boolean isStarted() {
            return this == STARTED_ONLINE || this == STARTED_OFFLINE;
        }
    }

    protected SessionM() {
    }

    public static synchronized SessionM getInstance() {
        if (instance == null) {
            instance = new SessionM();
        }
        return instance;
    }

    public synchronized State getSessionState() {
        return Session.getSession().getSessionState();
    }

    public SessionListener getSessionListener() {
        return this.sessionListener;
    }

    public void setSessionListener(SessionListener sessionListener) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set session listener called with listener: %s", sessionListener), new Throwable());
        }
        if (this.sessionListener != null) {
            Session.getSession().removeSessionListener(this.sessionListener);
        }
        this.sessionListener = sessionListener;
        Session.getSession().addSessionListener(sessionListener);
    }

    public ActivityListener getActivityListener() {
        return this.activityListener;
    }

    public void setActivityListener(ActivityListener activityListener) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set activity listener called with listener: %s", activityListener), new Throwable());
        }
        this.activityListener = activityListener;
    }

    public boolean isAutopresentMode() {
        return Session.getSession().isAutopresentMode();
    }

    public boolean isActivityPresented() {
        return Session.getSession().getCurrentActivityController() != null;
    }

    public void setAutopresentMode(boolean z) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set auto present mode called with value: %b", Boolean.valueOf(z)), new Throwable());
        }
        Session.getSession().setAutopresentMode(z);
    }

    public boolean isNewAchievementAvailable() {
        return Session.getSession().getUnclaimedAchievement() != null;
    }

    public Handler getListenerHandler() {
        return Session.getSession().getListenerHandler();
    }

    public void setListenerHandler(Handler handler) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set listener handler called with handler: %s", handler), new Throwable());
        }
        Session.getSession().setListenerHandler(handler);
    }

    public synchronized void startSession(Context context, String str) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("Starting session with key: %s", str), new Throwable());
        }
        if (context == null) {
            throw new NullPointerException("Could not initialize SessionM SDK due to null application context");
        }
        if (str == null || str.length() == 0) {
            throw new NullPointerException("Could not initialize SessionM SDK due to null or empty API key");
        }
        Session.getSession().startSession(context, str);
    }

    public void onActivityStart(android.app.Activity activity) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("onActivityStart called with activity %s", activity), new Throwable());
        }
        if (activity == null) {
            throw new NullPointerException("Activity is null");
        }
        Session.getSession().onActivityStart(activity);
    }

    public void onActivityResume(android.app.Activity activity) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("onActivityResume called with activity %s", activity), new Throwable());
        }
        if (activity == null) {
            throw new NullPointerException("Activity is null");
        }
        Session.getSession().onActivityResume(activity);
    }

    public void onActivityPause(android.app.Activity activity) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("onActivityPause called with activity %s", activity), new Throwable());
        }
        if (activity == null) {
            throw new NullPointerException("Activity is null");
        }
        Session.getSession().onActivityPause(activity);
    }

    public void onActivityStop(android.app.Activity activity) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("onActivityStop called with activity %s", activity), new Throwable());
        }
        if (activity == null) {
            throw new NullPointerException("Activity is null");
        }
        Session.getSession().onActivityStop(activity);
    }

    public synchronized void presentActivity(ActivityType activityType, Object... objArr) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("present activity called with activityType %s", activityType), new Throwable());
        }
        Session session = Session.getSession();
        if (session.getSessionState() != State.STOPPED) {
            if (session.getVisibleActivity() == null && !session.isExpandedPresentationMode()) {
                if (Log.isLoggable("SessionM", 5)) {
                    Log.w("SessionM", "Activity cannot be presented because currently running Android activity is unknown. Ensure your activity properly calls SessionM.onActivityXXX() notification methods or extends com.sessionm.api.BaseActivity");
                }
                session.notifyActivityUnavailable(null);
            } else {
                session.presentActivity(new Activity(activityType), objArr);
            }
        }
    }

    public synchronized void dismissActivity() {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", "dismiss activity called with activityType", new Throwable());
        }
        Session.getSession().dismissActivity();
    }

    public synchronized void logAction(String str) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("log action called with action: %s", str), new Throwable());
        }
        if (str == null || str.trim().length() == 0) {
            throw new NullPointerException("Action is null or empty string");
        }
        Session.getSession().logAction(str);
    }

    public synchronized ActivityType getCurrentActivityType() {
        ActivityController currentActivityController;
        currentActivityController = Session.getSession().getCurrentActivityController();
        return currentActivityController != null ? currentActivityController.getActivity().getActivityType() : null;
    }

    public synchronized Activity getCurrentActivity() {
        ActivityController currentActivityController;
        currentActivityController = Session.getSession().getCurrentActivityController();
        return currentActivityController != null ? currentActivityController.getActivity() : null;
    }

    public synchronized void setMetaData(Map<String, String> map) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set meta data called with meta data: %s", map), new Throwable());
        }
        Session.getSession().setMetaData(map);
    }

    public synchronized void setMetaData(String str, String str2) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set meta data called with meta data: %s %s", str, str2), new Throwable());
        }
        Session.getSession().setMetaData(str, str2);
    }

    public User getUser() {
        return Session.getSession().getUser();
    }

    public String getSDKVersion() {
        return Session.getSession().getSDKVersion();
    }

    public AchievementData getUnclaimedAchievement() {
        return Session.getSession().getUnclaimedAchievement();
    }

    public boolean collectsLocation() {
        return Session.getSession().collectsLocation();
    }

    public void setCollectionLocation(boolean z) {
        Session.getSession().setCollectionLocation(z);
    }

    public void logError(String str, String str2, Throwable th) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("log error called with meta data: %s %s %s", str, str2, th), new Throwable());
        }
        Session.getSession().logError(str, str2, th);
    }
}
