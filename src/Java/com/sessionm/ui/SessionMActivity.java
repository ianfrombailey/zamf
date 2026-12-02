package com.sessionm.ui;

import android.R;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.ViewGroup;
import com.sessionm.api.SessionM;
import com.sessionm.core.Session;
import java.util.Locale;
import java.util.Stack;

public class SessionMActivity extends Activity {
    public static final String INTENT_PARAM_CONTROLLER_ID = "controllerId";
    public static final String INTENT_PARAM_URL = "url";
    private Stack<ActivityController> controllerStack = new Stack<>();
    private boolean isInForeground;
    private ProgressViewController loadingIndicator;

    ProgressViewController getLoadingIndicator() {
        return this.loadingIndicator;
    }

    @Override
    protected void onCreate(Bundle bundle) {
        if (Build.VERSION.SDK_INT > 8) {
            requestWindowFeature(1);
        }
        super.onCreate(bundle);
        int i = getIntent().getExtras().getInt(INTENT_PARAM_CONTROLLER_ID);
        Session session = Session.getSession();
        if (session.getSessionState() == SessionM.State.STOPPED) {
            finish();
            return;
        }
        ActivityController currentActivityController = session.getCurrentActivityController();
        if (currentActivityController == null || currentActivityController.getControllerId() != i) {
            finish();
            return;
        }
        currentActivityController.setSessionMActivity(this);
        currentActivityController.setActivityContext(this);
        this.controllerStack.add(currentActivityController);
        ActivityController.State state = currentActivityController.getState();
        boolean z = state == ActivityController.State.PRESENTED || state == ActivityController.State.LOADING_CONTENT || state == ActivityController.State.LOADING_WEBVIEW || state == ActivityController.State.UNPRESENTABLE;
        boolean zIsBrowserDisplayed = currentActivityController.isBrowserDisplayed();
        if (z) {
            currentActivityController.resetWebView();
        }
        ViewGroup viewGroup = currentActivityController.getViewContainer().getViewGroup();
        viewGroup.setBackgroundColor(getResources().getColor(R.color.transparent));
        setContentView(viewGroup);
        setOrientations(currentActivityController.getOrientations());
        this.loadingIndicator = new ProgressViewController(this, new ProgressViewController.Listener() {
            @Override
            public void onReloadStarted() {
                SessionMActivity.this.loadContent();
            }

            @Override
            public void onCancel() {
                SessionMActivity.this.finish();
            }
        });
        ActivityController.State state2 = currentActivityController.getState();
        if (z || state2 == ActivityController.State.DISMISSED || state2 == ActivityController.State.LOADED_CONTENT) {
            this.loadingIndicator.present();
            loadContent();
        } else if (state2 == ActivityController.State.LOADED_WEBVIEW) {
            currentActivityController.displayView();
        } else if (state2 != ActivityController.State.PRESENTED) {
            this.loadingIndicator.present();
            if (state2 == ActivityController.State.UNPRESENTABLE) {
                this.loadingIndicator.setReloadPropmptState(true);
            }
        }
        if (zIsBrowserDisplayed) {
            currentActivityController.presentBrowser(null, false);
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        this.isInForeground = true;
        if (this.loadingIndicator != null && this.loadingIndicator.isPresented() && this.loadingIndicator.isReloadPromptState()) {
            this.loadingIndicator.setReloadPropmptState(false);
            loadContent();
        }
    }

    @Override
    protected void onPause() {
        super.onPause();
        this.isInForeground = false;
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (this.loadingIndicator != null) {
            this.loadingIndicator.dismiss();
        }
    }

    @Override
    public void finish() {
        finish(true);
    }

    @Override
    public void onBackPressed() {
        ActivityController currentActivityController = getCurrentActivityController();
        if (currentActivityController == null) {
            if (Log.isLoggable("SessionM.Activity", 6)) {
                Log.e("SessionM.Activity", String.format("null controller encountered while handling back button press. This shouldn't happen.", new Object[0]));
            }
        } else if (currentActivityController.isBrowserDisplayed()) {
            currentActivityController.dismissBrowser(false);
        } else {
            currentActivityController.dismiss();
        }
    }

    public void finish(boolean z) {
        super.finish();
        ActivityController currentActivityController = getCurrentActivityController();
        if (z && currentActivityController != null) {
            currentActivityController.setSessionMActivity(null);
            currentActivityController.dismiss();
        }
    }

    public boolean isInForeground() {
        return this.isInForeground;
    }

    void pushActivityController(ActivityController activityController) {
        if (Log.isLoggable("SessionM.Activity", 3)) {
            Log.d("SessionM.Activity", String.format(Locale.US, "pushing activity controller: %s", activityController));
        }
        this.controllerStack.add(activityController);
        activityController.setSessionMActivity(this);
        setOrientations(activityController.getOrientations());
        ViewGroup viewGroup = activityController.getViewContainer().getViewGroup();
        addContentView(viewGroup, viewGroup.getLayoutParams());
    }

    ActivityController popActivityController() {
        ActivityController activityControllerPop = this.controllerStack.pop();
        if (Log.isLoggable("SessionM.Activity", 3)) {
            Log.d("SessionM.Activity", String.format(Locale.US, "popping activity controller: %s", activityControllerPop));
        }
        ActivityController currentActivityController = getCurrentActivityController();
        if (currentActivityController != null) {
            setOrientations(currentActivityController.getOrientations());
        }
        return currentActivityController;
    }

    ActivityController getCurrentActivityController() {
        if (this.controllerStack.isEmpty()) {
            return null;
        }
        return this.controllerStack.peek();
    }

    private void loadContent() {
        final ActivityController activityController = getCurrentActivityController();
        activityController.prepare(new ActivityController.PrepareListener() {
            @Override
            public void onPrepared() {
                SessionMActivity sessionMActivity = activityController.getSessionMActivity();
                if (sessionMActivity != null) {
                    sessionMActivity.getLoadingIndicator().dismiss();
                    activityController.displayView();
                }
            }

            @Override
            public void onFailure(Throwable th) {
                activityController.getActivityContext().runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        SessionMActivity sessionMActivity = activityController.getSessionMActivity();
                        if (sessionMActivity != null) {
                            sessionMActivity.getLoadingIndicator().setReloadPropmptState(true);
                        }
                    }
                });
            }
        });
    }

    private void setOrientations(String[] strArr) {
        int i = -1;
        if (strArr != null) {
            int length = strArr.length;
            int i2 = 0;
            while (i2 < length) {
                int androidOrientation = getAndroidOrientation(strArr[i2]) | i;
                i2++;
                i = androidOrientation;
            }
        }
        setRequestedOrientation(i);
    }

    @SuppressLint({"InlinedApi"})
    private int getAndroidOrientation(String str) {
        if (str.equalsIgnoreCase("portrait")) {
            return 1;
        }
        if (str.equalsIgnoreCase("portrait-upside-down")) {
            return Build.VERSION.SDK_INT >= 10 ? 9 : 1;
        }
        if (!str.equalsIgnoreCase("landscape") && !str.equalsIgnoreCase("landscape-right")) {
            if (str.equalsIgnoreCase("landscape-left")) {
                return Build.VERSION.SDK_INT >= 10 ? 8 : 0;
            }
            return -1;
        }
        return 0;
    }
}
