package com.sessionm.api;

import com.sessionm.core.AchievementImpl;
import com.sessionm.core.Session;
import com.sessionm.ui.ActivityController;

public class AchievementActivity extends Activity {
    public static final String TAG = "SessionM.CA";
    private AchievementImpl achievement;
    private AchievementActivityState state;

    private enum AchievementActivityState {
        UNPRESENTED,
        PRESENTED,
        CLAIMED,
        CANCELLED
    }

    public enum AchievementDismissType {
        CLAIMED,
        CANCELLED
    }

    public AchievementActivity(AchievementData achievementData) {
        super(SessionM.ActivityType.ACHIEVEMENT);
        this.state = AchievementActivityState.UNPRESENTED;
        this.achievement = (AchievementImpl) achievementData;
        this.state = AchievementActivityState.UNPRESENTED;
    }

    public final AchievementData getAchievement() {
        return this.achievement;
    }

    public final synchronized void notifyPresented() throws AchievementActivityIllegalStateException {
        if (!this.state.equals(AchievementActivityState.UNPRESENTED) || !getAchievementImpl().getState().equals(AchievementImpl.AchievementState.UNCLAIMED)) {
            throw new AchievementActivityIllegalStateException("Activity was presented but was not in unpresented state.");
        }
        this.state = AchievementActivityState.PRESENTED;
        Session session = Session.getSession();
        if (session.getCurrentActivityController() != null) {
            throw new AchievementActivityIllegalStateException("A different activity is already presented");
        }
        if (!session.notifyCustomAchievementPresented(this)) {
            throw new AchievementActivityIllegalStateException("Cannot present achievement on current Android activity.");
        }
        this.achievement.setState(AchievementImpl.AchievementState.PRESENTED);
    }

    public final synchronized void notifyDismissed(AchievementDismissType achievementDismissType) throws AchievementActivityIllegalStateException {
        if (achievementDismissType.equals(AchievementDismissType.CLAIMED)) {
            notifyClaimed();
        } else {
            notifyCancelled();
        }
    }

    @Override
    public final synchronized boolean isAndroidActivity() {
        return this.state == AchievementActivityState.CLAIMED;
    }

    private void notifyClaimed() throws AchievementActivityIllegalStateException {
        Session session = Session.getSession();
        if (!this.state.equals(AchievementActivityState.PRESENTED)) {
            throw new AchievementActivityIllegalStateException("Invalid claim call on custom activity - not in presented state.");
        }
        ActivityController currentActivityController = session.getCurrentActivityController();
        if (currentActivityController == null || !equals(currentActivityController.getActivity())) {
            Activity activity = null;
            if (currentActivityController != null) {
                activity = currentActivityController.getActivity();
            }
            throw new AchievementActivityIllegalStateException(String.format("A different activity is already presented or current activity has been dismissed: %s", activity));
        }
        this.state = AchievementActivityState.CLAIMED;
        this.achievement.setState(AchievementImpl.AchievementState.CLAIMED);
        session.notifyCustomAchievementActivityClaimed(this);
    }

    private void notifyCancelled() {
        if (!this.state.equals(AchievementActivityState.CANCELLED)) {
            Session.getSession().dismissActivity();
            this.state = AchievementActivityState.CANCELLED;
        }
    }

    private AchievementImpl getAchievementImpl() {
        return this.achievement;
    }
}
