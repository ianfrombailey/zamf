package com.glu.blammo;

import com.glu.plugins.aads.sessionm.AchievementInfo;
import com.glu.plugins.aads.sessionm.SessionMCallbacks;
import com.glu.plugins.ajavatools.AJTUI;

public class BlammoSessionMCallbacks implements SessionMCallbacks {
    // status 3: the activity became unavailable while the portal was up.
    @Override
    public void onActivityStatusChanged(int status) {
        if (Blammo.sessionM != null && Blammo.sessionM.wasPortalLaunched() && status == 3) {
            AJTUI.ShowToast("Session M Unavailable");
            Blammo.sessionM.setPortalLaunched(false);
        }
    }

    @Override
    public void onUnclaimedAchievementReceived(AchievementInfo achievement) {
    }

    @Override
    public void onSessionStatusChanged(int status) {
    }

    @Override
    public void onSessionFailed(int error) {
    }
}
