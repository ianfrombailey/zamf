package com.sessionm.api.ext;

import android.util.Log;
import com.sessionm.core.Config;
import com.sessionm.core.Session;

public class SessionM extends com.sessionm.api.SessionM {
    public static synchronized SessionM getInstance() {
        SessionM sessionM;
        if (instance == null) {
            instance = new SessionM();
        } else if (!(instance instanceof SessionM)) {
            Log.e("SessionM", "Cannot use both public and extended SessionM accessors interchangeably. Ensure that your app is calling either com.sessionm.api.SessionM or com.sessionm.api.ext.SessionM getInstance()");
            sessionM = null;
        }
        sessionM = (SessionM) instance;
        return sessionM;
    }

    public void setExpandedPresentationMode(boolean z) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set expanded presentation mode called with value: %b", Boolean.valueOf(z)), new Throwable());
        }
        Session.getSession().setExpandedPresentationMode(z);
    }

    public boolean isExpandedPresentationMode() {
        return Session.getSession().isExpandedPresentationMode();
    }

    public Config getConfig() {
        return Config.getInstance();
    }

    public void setSkipBlacklist(boolean z) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set skip blacklist called with value: %d", Boolean.valueOf(z)), new Throwable());
        }
        Session.getSession().setSkipBlacklist(z);
    }

    public void stopSession() {
        Session.getSession().stopSession();
    }

    public String getUserAppId() {
        return Session.getSession().getDeviceID();
    }

    public boolean isSessionAutoStartEnabled() {
        return Session.getSession().isSessionAutoStartEnabled();
    }

    public void setSessionAutoStartEnabled(boolean z) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set session auto start enabled called with value: %b", Boolean.valueOf(z)), new Throwable());
        }
        Session.getSession().setSessionAutoStartEnabled(z);
    }

    public void setFragmentFrameLayoutId(int i) {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("set fragement layout id called with id: %d", Integer.valueOf(i)), new Throwable());
        }
        Session.getSession().setFragmentFrameLayoutId(i);
    }

    public int getFragmentFrameLayoutId() {
        return Session.getSession().getFragmentFrameLayoutId();
    }

    public void prepareAdvertisement() {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("prepare advertisement called", new Object[0]), new Throwable());
        }
        Session.getSession().prepareAdvertisement();
    }

    public void presentAdvertisement() {
        if (Log.isLoggable("SessionM", 2)) {
            Log.v("SessionM", String.format("present advertisement called", new Object[0]), new Throwable());
        }
        Session.getSession().presentAdvertisement();
    }
}
