package com.glu.plugins.aads.sessionm;

import android.app.Activity;
import android.widget.FrameLayout;
import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.sessionm.api.AchievementData;
import com.sessionm.api.ActivityListener;
import com.sessionm.api.SessionListener;
import com.sessionm.api.SessionM;
import com.sessionm.api.User;
import java.util.Map;
import org.slf4j.ext.XLogger;
import org.slf4j.ext.XLoggerFactory;

public class SessionMGluImpl implements SessionMGlu {
    private final SessionMCallbacks callbacks;
    private final AAdsPlatformEnvironment env;
    private final XLogger log = XLoggerFactory.getXLogger(getClass());
    private boolean portalLaunched = false;

    public SessionMGluImpl(String appID, AAdsPlatformEnvironment env, SessionMCallbacks callbacks) {
        this.log.entry(appID, env, callbacks);
        this.env = env;
        this.callbacks = callbacks;
        SessionM sm = SessionM.getInstance();
        sm.startSession(env.getCurrentActivity(), appID);
        sm.setActivityListener(new ActivityListenerImpl());
        sm.setSessionListener(new SessionListenerImpl());
        sm.setAutopresentMode(false);
    }

    @Override
    public void destroy() {
        this.log.entry(new Object[0]);
        SessionM sm = SessionM.getInstance();
        sm.setActivityListener(null);
        sm.setSessionListener(null);
        sm.onActivityPause(this.env.getCurrentActivity());
        sm.onActivityStop(this.env.getCurrentActivity());
    }

    @Override
    public boolean isAutoPresentModeEnabled() {
        return SessionM.getInstance().isAutopresentMode();
    }

    @Override
    public boolean onBackPressed() {
        SessionM inst = SessionM.getInstance();
        if (!inst.isActivityPresented()) {
            return false;
        }
        this.log.debug("Dismiss popup");
        inst.dismissActivity();
        return true;
    }

    @Override
    public void setAutoPresentModeEnabled(boolean enabled) {
        this.log.entry(Boolean.valueOf(enabled));
        SessionM.getInstance().setAutopresentMode(enabled);
    }

    @Override
    public void launchPortal() {
        this.log.entry(new Object[0]);
        this.portalLaunched = true;
        SessionM.getInstance().presentActivity(SessionM.ActivityType.PORTAL, new Object[0]);
    }

    public boolean wasPortalLaunched() {
        return this.portalLaunched;
    }

    public void setPortalLaunched(boolean value) {
        this.portalLaunched = value;
    }

    @Override
    public void logAction(String action) {
        this.log.entry(action);
        SessionM.getInstance().logAction(action);
    }

    @Override
    public void showAchievement() {
        this.log.entry(new Object[0]);
        SessionM.getInstance().presentActivity(SessionM.ActivityType.ACHIEVEMENT, new Object[0]);
    }

    @Override
    public AchievementInfo getLastUnclaimedAchievement() {
        this.log.entry(new Object[0]);
        AchievementData achievement = SessionM.getInstance().getUnclaimedAchievement();
        if (achievement == null) {
            return null;
        }
        return new AchievementInfo(achievement);
    }

    @Override
    public int getSessionStatus() {
        SessionM.State state = SessionM.getInstance().getSessionState();
        return convertSessionStatus(state);
    }

    @Override
    public UserInfo getUserInfo() {
        this.log.entry(new Object[0]);
        User user = SessionM.getInstance().getUser();
        if (user != null) {
            return new UserInfo(user);
        }
        return null;
    }

    @Override
    public void onPause(Activity activity) {
        SessionM.getInstance().onActivityPause(activity);
    }

    @Override
    public void onResume(Activity activity) {
        SessionM.getInstance().onActivityResume(activity);
    }

    @Override
    public void onStart(Activity activity) {
        SessionM.getInstance().onActivityStart(activity);
    }

    @Override
    public void onStop(Activity activity) {
        SessionM.getInstance().onActivityStop(activity);
    }

    private static int convertSessionStatus(SessionM.State state) {
        switch (state) {
            case STARTED_OFFLINE:
                return 1;
            case STARTED_ONLINE:
                return 2;
            case STARTING:
                return 3;
            case STOPPED:
                return 4;
            case STOPPING:
                return 5;
            default:
                return 0;
        }
    }

    private static int convertSessionError(int error) {
        switch (error) {
            case 0:
                return 3;
            case 1:
            default:
                return 1;
            case 2:
                return 5;
            case 3:
                return 7;
            case 4:
                return 4;
            case 5:
                return 2;
        }
    }

    private class ActivityListenerImpl implements ActivityListener {
        private ActivityListenerImpl() {
        }

        @Override
        public void onDismissed(SessionM instance) {
            SessionMGluImpl.this.callbacks.onActivityStatusChanged(1);
        }

        @Override
        public void onPresented(SessionM instance) {
            SessionMGluImpl.this.callbacks.onActivityStatusChanged(2);
        }

        @Override
        public void onUnavailable(SessionM instance) {
            SessionMGluImpl.this.callbacks.onActivityStatusChanged(3);
        }

        @Override
        public void onUserAction(SessionM instance, ActivityListener.UserAction action, Map<String, String> data) {
        }

        @Override
        public boolean shouldAutopresentActivity(SessionM instance) {
            return instance.isAutopresentMode();
        }

        @Override
        public FrameLayout viewGroupForActivity(SessionM instance) {
            return null;
        }
    }

    private class SessionListenerImpl implements SessionListener {
        private SessionListenerImpl() {
        }

        @Override
        public void onSessionFailed(SessionM instance, int error) {
            SessionMGluImpl.this.callbacks.onSessionFailed(SessionMGluImpl.convertSessionError(error));
        }

        @Override
        public void onSessionStateChanged(SessionM instance, SessionM.State state) {
            SessionMGluImpl.this.callbacks.onSessionStatusChanged(SessionMGluImpl.convertSessionStatus(state));
        }

        @Override
        public void onUnclaimedAchievement(SessionM instance, AchievementData achievement) {
            AchievementInfo ai = achievement != null ? new AchievementInfo(achievement) : null;
            SessionMGluImpl.this.callbacks.onUnclaimedAchievementReceived(ai);
        }

        @Override
        public void onUserUpdated(SessionM instance, User user) {
        }
    }
}
