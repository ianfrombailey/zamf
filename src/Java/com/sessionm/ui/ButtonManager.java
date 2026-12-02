package com.sessionm.ui;

import android.content.SharedPreferences;
import android.util.Log;
import com.sessionm.api.AchievementData;
import com.sessionm.api.SessionListener;
import com.sessionm.api.SessionM;
import com.sessionm.api.User;
import com.sessionm.core.Session;
import java.lang.ref.WeakReference;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Set;

public class ButtonManager implements SessionListener {
    static final String PORTAL_BUTTON_FIRST_LAUNCH = "SMFirstLaunch";
    public static final String PORTAL_FILE_NAME = "SMPortalButtonFile";
    private static ButtonManager instance;
    private ButtonState buttonState;
    private Set<WeakReference<PortalButton>> buttons = new HashSet();
    private boolean initialized;
    private LabelState labelState;

    public enum ButtonState {
        BUTTON_STATE_ENABLED,
        BUTTON_STATE_DISABLED
    }

    public enum LabelState {
        LABEL_STATE_NEW,
        LABEL_STATE_NORMAL,
        LABEL_STATE_HIDDEN
    }

    public static synchronized ButtonManager getInstance() {
        if (instance == null) {
            instance = new ButtonManager();
        }
        Session session = Session.getSession();
        if (!instance.isInitialized() && session.getApplicationContext() != null) {
            instance.saveButtonFile();
            instance.initialized = true;
        }
        return instance;
    }

    private ButtonManager() {
        Session session = Session.getSession();
        setButtonStateWithSessionState(session.getSessionState());
        setLabelState(LabelState.LABEL_STATE_HIDDEN);
        session.addSessionListener(this);
    }

    private void saveButtonFile() {
        Session session = Session.getSession();
        SharedPreferences sharedPreferences = session.getApplicationContext().getSharedPreferences("SMPortalButtonFile", 0);
        boolean firstLaunch = !sharedPreferences.getBoolean("SMFirstLaunch", false);
        if (firstLaunch) {
            setLabelState(LabelState.LABEL_STATE_NEW);
            try {
                SharedPreferences.Editor editorEdit = sharedPreferences.edit();
                editorEdit.putBoolean("SMFirstLaunch", true);
                editorEdit.commit();
            } catch (Exception e) {
                if (Log.isLoggable("SessionM", 6)) {
                    Log.e("SessionM", "Exception saving portal button first launch info", e);
                }
            }
        } else {
            setLabelStateWithUser(session.getUser());
        }
    }

    public synchronized void registerButton(PortalButton portalButton) {
        this.buttons.add(new WeakReference<>(portalButton));
    }

    public void buttonPressed() {
        Session session = Session.getSession();
        setButtonStateWithSessionState(session.getSessionState());
        setLabelStateWithUser(session.getUser());
        notifyPortalButtons();
    }

    public LabelState getLabelState() {
        return this.labelState;
    }

    public void setLabelState(LabelState labelState) {
        this.labelState = labelState;
    }

    public ButtonState getButtonState() {
        return this.buttonState;
    }

    public void setButtonState(ButtonState buttonState) {
        this.buttonState = buttonState;
    }

    @Override
    public void onSessionStateChanged(SessionM sessionM, SessionM.State state) {
        setButtonStateWithSessionState(state);
        setLabelStateWithUser(sessionM.getUser());
        notifyPortalButtons();
    }

    @Override
    public void onSessionFailed(SessionM sessionM, int i) {
    }

    public synchronized void resetManager() {
        if (instance != null) {
            Session session = Session.getSession();
            SharedPreferences.Editor editorEdit = session.getApplicationContext().getSharedPreferences("SMPortalButtonFile", 0).edit();
            editorEdit.clear();
            editorEdit.commit();
            session.removeSessionListener(instance);
            instance = null;
        }
    }

    @Override
    public void onUserUpdated(SessionM sessionM, User user) {
        if (this.labelState == null || !this.labelState.equals(LabelState.LABEL_STATE_NEW)) {
            setLabelStateWithUser(user);
        }
        notifyPortalButtons();
    }

    private void setButtonStateWithSessionState(SessionM.State state) {
        if (state == SessionM.State.STARTED_ONLINE) {
            setButtonState(ButtonState.BUTTON_STATE_ENABLED);
        } else {
            setButtonState(ButtonState.BUTTON_STATE_DISABLED);
        }
    }

    private void setLabelStateWithUser(User user) {
        if (user.getUnclaimedAchievementCount() > 0) {
            setLabelState(LabelState.LABEL_STATE_NORMAL);
        } else {
            setLabelState(LabelState.LABEL_STATE_HIDDEN);
        }
    }

    private synchronized void notifyPortalButtons() {
        Iterator<WeakReference<PortalButton>> it = this.buttons.iterator();
        while (it.hasNext()) {
            WeakReference<PortalButton> next = it.next();
            if (next.get() == null) {
                it.remove();
            } else {
                next.get().updateButton();
            }
        }
    }

    public Set<WeakReference<PortalButton>> getButtons() {
        return this.buttons;
    }

    public boolean isInitialized() {
        return this.initialized;
    }

    public void setInitialized(boolean z) {
        this.initialized = z;
    }

    @Override
    public void onUnclaimedAchievement(SessionM sessionM, AchievementData achievementData) {
    }
}
