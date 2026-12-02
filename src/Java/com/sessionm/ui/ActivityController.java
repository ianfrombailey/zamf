package com.sessionm.ui;

import android.app.Activity;
import android.app.Dialog;
import android.content.ComponentCallbacks2;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.view.WindowManager;
import android.view.animation.Animation;
import android.view.animation.LayoutAnimationController;
import android.view.animation.TranslateAnimation;
import android.webkit.CookieManager;
import android.webkit.JavascriptInterface;
import android.widget.FrameLayout;
import android.widget.RelativeLayout;
import android.widget.VideoView;
import com.sessionm.a.f;
import com.sessionm.a.g;
import com.sessionm.a.h;
import com.sessionm.api.AchievementActivity;
import com.sessionm.api.ActivityListener;
import com.sessionm.api.SessionM;
import com.sessionm.core.AchievementImpl;
import com.sessionm.core.Session;
import com.sessionm.cpi.CPIHelper;
import com.sessionm.cpi.PackageTrackingList;
import com.sessionm.json.JSONObject;
import java.lang.reflect.Method;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import org.json.JSONArray;

public class ActivityController implements SessionMViewContainer.SessionMViewContainerListener {
    static final String TAG = "SessionM.Activity";
    private static int controllerCounter;
    private static final Map<String, Integer> xPosFlagMap = new HashMap();
    private static final Map<String, Integer> yPosFlagMap = new HashMap();
    private Activity activityContext;
    private JSONObject activityData;
    private SessionMViewContainer browserViewContainer;
    private f contentRequest;
    private final int controllerId;
    private JSONObject forecast;
    private JSInterfaceListener jsInterfaceListener;
    private String lastBrowserUrl;
    private LoadWebViewListener loadWebViewListener;
    private String[] orientations;
    private ActivityController parentController;
    private final Activity presentingActivity;
    private ActivityController presentingController;
    private FrameLayout providedViewGroup;
    private Session session;
    private SessionMActivity sessionMActivity;
    private SessionMViewContainer sessionMViewContainer;
    private com.sessionm.api.Activity smActivity;
    private StateChangeListener stateChangeListener;
    private ViewGroup.LayoutParams layoutParams = new ViewGroup.LayoutParams(-1, -1);
    private State state = State.DISMISSED;

    public interface LoadContentListener {
        void onContentLoaded(String str, String str2);

        void onFailure(Throwable th);
    }

    interface LoadWebViewListener {
        void onFailure(Throwable th);

        void onWebViewLoaded();
    }

    public interface PrepareListener {
        void onFailure(Throwable th);

        void onPrepared();
    }

    public enum State {
        DISMISSED,
        LOADING_CONTENT,
        LOADED_CONTENT,
        LOADING_WEBVIEW,
        LOADED_WEBVIEW,
        PRESENTED,
        DISMISSING,
        UNPRESENTABLE
    }

    public interface StateChangeListener {
        void onStateChange(ActivityController activityController, State state);
    }

    static {
        xPosFlagMap.put("left", 3);
        xPosFlagMap.put("right", 5);
        xPosFlagMap.put("center", 1);
        xPosFlagMap.put("middle", 1);
        yPosFlagMap.put("bottom", 80);
        yPosFlagMap.put("top", 48);
        yPosFlagMap.put("center", 16);
        yPosFlagMap.put("middle", 16);
        controllerCounter = 0;
    }

    public ActivityController(com.sessionm.api.Activity activity, Activity activity2, String str) {
        int i = controllerCounter + 1;
        controllerCounter = i;
        this.controllerId = i;
        this.session = Session.getSession();
        this.activityContext = activity2;
        this.presentingActivity = activity2;
        this.smActivity = activity;
        if (this.smActivity instanceof AchievementActivity) {
            setState(State.PRESENTED);
            callOnPresentedListener();
            this.contentRequest = new f(f.d.CLAIM, Session.getSession().getApiKey(), ((AchievementImpl) ((AchievementActivity) this.smActivity).getAchievement()).getAchievementId());
        }
        if (str != null) {
            this.contentRequest = new f(str, f.d.CONTENT, new Object[0]);
        }
    }

    public void setForecast(JSONObject jSONObject) {
        this.forecast = jSONObject;
    }

    private void setPresentingController(ActivityController activityController) {
        this.presentingController = activityController;
    }

    private void setParentController(ActivityController activityController) {
        this.parentController = activityController;
    }

    int getControllerId() {
        return this.controllerId;
    }

    public void setStateChangeListener(StateChangeListener stateChangeListener) {
        this.stateChangeListener = stateChangeListener;
    }

    public Activity getActivityContext() {
        return this.activityContext;
    }

    public Activity getPresentingActivity() {
        return this.presentingActivity;
    }

    public void setActivityContext(Activity activity) {
        this.activityContext = activity;
    }

    public synchronized State getState() {
        return this.state;
    }

    private synchronized void setState(State state) {
        if (this.state != State.PRESENTED || state == State.DISMISSING) {
            if (state != this.state && this.stateChangeListener != null) {
                this.stateChangeListener.onStateChange(this, state);
            }
            this.state = state;
        }
    }

    String[] getOrientations() {
        return this.session.isPortalOrientationLocked() ? new String[]{"portrait"} : this.orientations;
    }

    private void setOrientations(String[] strArr) {
        this.orientations = strArr;
    }

    void setSessionMActivity(SessionMActivity sessionMActivity) {
        this.sessionMActivity = sessionMActivity;
    }

    public SessionMActivity getSessionMActivity() {
        return this.sessionMActivity;
    }

    public boolean isInForeground() {
        return this.smActivity.getActivityType() == SessionM.ActivityType.ACHIEVEMENT || (this.sessionMActivity != null && this.sessionMActivity.isInForeground());
    }

    public void loadActivity(final LoadContentListener loadContentListener) {
        if (loadContentListener == null) {
            throw new NullPointerException("LoadContentListener is null.");
        }
        SessionM.ActivityType activityType = this.smActivity.getActivityType();
        if (this.contentRequest == null) {
            String str = String.format("Unable to load content for activityType: %s", activityType);
            if (Log.isLoggable(TAG, 5)) {
                Log.w(TAG, str);
            }
            loadContentListener.onFailure(new Throwable(str));
            return;
        }
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Loading content, url: " + this.contentRequest.getUrl());
        }
        setState(State.LOADING_CONTENT);
        if (this.smActivity.isAndroidActivity()) {
            this.contentRequest.a(f.a.CACHE_CONTROL.getKey(), "no-cache");
        }
        this.contentRequest.a(f.c.HIGH);
        this.contentRequest.a(new g() {
            @Override
            public void onReplyReceived(f fVar) {
                if (fVar.h() == null) {
                    if (ActivityController.this.getState() != State.DISMISSED && ActivityController.this.getState() != State.DISMISSING) {
                        ActivityController.this.setState(State.LOADED_CONTENT);
                        String strB = null;
                        if (fVar.j() != null) {
                            strB = fVar.j().B();
                        }
                        loadContentListener.onContentLoaded(fVar.getUrl(), strB);
                        return;
                    }
                    return;
                }
                if (Log.isLoggable(ActivityController.TAG, 3)) {
                    Log.d(ActivityController.TAG, "Failed to load activity content, reason: " + fVar.h().getMessage());
                }
                ActivityController.this.setState(State.UNPRESENTABLE);
                loadContentListener.onFailure(fVar.h());
            }
        });
        this.contentRequest.send();
    }

    private void loadWebView(final String baseUrl, final String content, LoadWebViewListener loadWebViewListener) {
        this.loadWebViewListener = loadWebViewListener;
        getActivityContext().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (ActivityController.this.getState() != State.DISMISSED) {
                    if (Log.isLoggable(ActivityController.TAG, 3)) {
                        Log.d(ActivityController.TAG, "Start web view loading, url: " + baseUrl);
                    }
                    if (Log.isLoggable(ActivityController.TAG, 2)) {
                        Log.v(ActivityController.TAG, "Web view content: " + content);
                    }
                    ActivityController.this.setState(State.LOADING_WEBVIEW);
                    ActivityController.this.getViewContainer().loadContent(baseUrl, content);
                }
            }
        });
    }

    public SessionMViewContainer getViewContainer() {
        if (this.sessionMViewContainer == null) {
            this.sessionMViewContainer = new SessionMViewContainer(getActivityContext(), SessionMViewContainer.WebViewType.NORMAL, this);
            this.sessionMViewContainer.setListener(this);
            Session.getSession().getHttpClient().a();
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, "Created web view");
            }
        }
        return this.sessionMViewContainer;
    }

    void resetWebView() {
        this.session.getHttpClient().b();
        if (this.browserViewContainer != null) {
            removeView(this.browserViewContainer);
            this.browserViewContainer = null;
        }
        if (this.sessionMViewContainer != null) {
            removeView(this.sessionMViewContainer);
            this.sessionMViewContainer = null;
        }
    }

    public ViewGroup.LayoutParams getLayoutParams() {
        return this.layoutParams;
    }

    public void displayView() {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Display view");
        }
        executeJavascript(String.format("GreyhoundEventDispatcher.dispatch('load',%s);", getActivityData().toString()));
        getViewContainer().getViewGroup().setVisibility(0);
        boolean z = this.presentingController == null && getState() != State.PRESENTED;
        setState(State.PRESENTED);
        if (z && getActivity().getActivityType() == SessionM.ActivityType.ACHIEVEMENT) {
            callOnPresentedListener();
        }
    }

    protected void callOnPresentedListener() {
        this.session.getListenerHandler().post(new Runnable() {
            @Override
            public void run() {
                if (ActivityController.this.smActivity.isAndroidActivity() || ActivityController.this.getState() == State.PRESENTED) {
                    SessionM sessionM = SessionM.getInstance();
                    ActivityListener activityListener = sessionM.getActivityListener();
                    if (activityListener != null) {
                        try {
                            activityListener.onPresented(sessionM);
                        } catch (Throwable th) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(SessionM.TAG, "Exception calling ActivityListener.onPresented()", th);
                            }
                        }
                    }
                    ComponentCallbacks2 presentingActivity = ActivityController.this.getPresentingActivity();
                    if ((presentingActivity instanceof ActivityListener) && presentingActivity != activityListener) {
                        try {
                            ((ActivityListener) presentingActivity).onPresented(sessionM);
                        } catch (Throwable th2) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(SessionM.TAG, "Exception calling ActivityListener.onPresented()", th2);
                            }
                        }
                    }
                }
            }
        });
    }

    private void callOnUserActionListener(final ActivityListener.UserAction userAction, final Map<String, String> data) {
        final Activity activity = getPresentingActivity();
        final SessionM smInstance = SessionM.getInstance();
        if (smInstance.getActivityListener() != null || (activity instanceof ActivityListener)) {
            this.session.getListenerHandler().post(new Runnable() {
                @Override
                public void run() {
                    ActivityListener activityListener = smInstance.getActivityListener();
                    if (activityListener != null) {
                        try {
                            activityListener.onUserAction(smInstance, userAction, data);
                        } catch (Throwable th) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(ActivityController.TAG, "Exception calling ActivityListener.onUserAction()", th);
                            }
                        }
                    }
                    if ((activity instanceof ActivityListener) && activity != activityListener) {
                        try {
                            ((ActivityListener) activity).onUserAction(smInstance, userAction, data);
                        } catch (Throwable th2) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(ActivityController.TAG, "Exception calling ActivityListener.onUserAction()", th2);
                            }
                        }
                    }
                }
            });
        }
    }

    protected void launchDisplayContainer() {
        final Activity activity = getActivityContext();
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (!ActivityController.this.smActivity.isAndroidActivity()) {
                    ViewGroup viewGroup = ActivityController.this.sessionMViewContainer.getViewGroup();
                    if (viewGroup.getParent() == null) {
                        if (ActivityController.this.providedViewGroup != null) {
                            ActivityController.this.providedViewGroup.addView(viewGroup, viewGroup.getLayoutParams());
                            return;
                        } else {
                            activity.addContentView(viewGroup, viewGroup.getLayoutParams());
                            return;
                        }
                    }
                    return;
                }
                if (Log.isLoggable(ActivityController.TAG, 3)) {
                    Log.d(ActivityController.TAG, "Launch activity");
                }
                Intent intent = new Intent(ActivityController.this.getActivityContext(), SessionMActivity.class);
                Bundle bundle = new Bundle();
                bundle.putInt(SessionMActivity.INTENT_PARAM_CONTROLLER_ID, ActivityController.this.controllerId);
                intent.putExtras(bundle);
                activity.startActivity(intent);
            }
        });
    }

    protected void removeView(SessionMViewContainer sessionMViewContainer) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format("Removing view: %s", sessionMViewContainer));
        }
        ViewParent parent = sessionMViewContainer.getViewGroup().getParent();
        if (parent != null && (parent instanceof ViewGroup)) {
            ((ViewGroup) parent).removeView(sessionMViewContainer.getViewGroup());
            sessionMViewContainer.destroy();
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, String.format("View removed and destroyed %s.", sessionMViewContainer));
                return;
            }
            return;
        }
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format("Unable to remove view: %s", sessionMViewContainer));
        }
        if (parent != null) {
            Log.e(TAG, "Problem removing web view from view hierarchy because parent is not ViewGroup, parent: " + parent);
        }
    }

    public void present() {
        getActivityContext().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                String url;
                if (Log.isLoggable(ActivityController.TAG, 3)) {
                    if (ActivityController.this.contentRequest != null) {
                        url = ActivityController.this.contentRequest.getUrl();
                    } else {
                        url = "";
                    }
                    Log.d(ActivityController.TAG, String.format(Locale.US, "Present activity, type: %s, URL: %s ", ActivityController.this.getActivity().getActivityType(), url));
                }
                if (ActivityController.this.smActivity.isAndroidActivity()) {
                    ActivityController.this.launchDisplayContainer();
                    if (!(ActivityController.this.smActivity instanceof AchievementActivity)) {
                        ActivityController.this.callOnPresentedListener();
                        return;
                    }
                    return;
                }
                ActivityController.this.prepare(new PrepareListener() {
                    @Override
                    public void onPrepared() {
                        ActivityController.this.displayView();
                    }

                    @Override
                    public void onFailure(Throwable th) {
                        ActivityController.this.dismiss();
                    }
                });
            }
        });
    }

    public void dismiss() {
        dismiss(true);
    }

    protected void dismiss(final boolean notifyActivityListener) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format("Dismiss called with current state: %s", this.state));
        }
        if (this.state != State.DISMISSED && this.state != State.DISMISSING) {
            getActivityContext().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    boolean z2 = false;
                    if (ActivityController.this.sessionMViewContainer == null) {
                        ActivityController.this.setState(State.DISMISSED);
                        ActivityController.this.session.notifyControllerFinished(ActivityController.this);
                        if ((ActivityController.this.smActivity instanceof AchievementActivity) && notifyActivityListener) {
                            ActivityController.this.callOnDismissedListener();
                            return;
                        }
                        return;
                    }
                    ActivityController.this.setState(State.DISMISSING);
                    ActivityController.this.session.getHttpClient().b();
                    if (ActivityController.this.isBrowserDisplayed()) {
                        ActivityController.this.dismissBrowser(false);
                    }
                    if (ActivityController.this.sessionMActivity != null) {
                        ActivityController.this.sessionMActivity.popActivityController();
                        if (ActivityController.this.sessionMActivity.getCurrentActivityController() == null && notifyActivityListener) {
                            ActivityController.this.sessionMActivity.finish(false);
                        }
                        ActivityController.this.sessionMActivity = null;
                    }
                    ActivityController.this.removeView(ActivityController.this.sessionMViewContainer);
                    ActivityController.this.sessionMViewContainer = null;
                    if (Log.isLoggable(ActivityController.TAG, 3)) {
                        Log.d(ActivityController.TAG, "Destroyed view container.");
                    }
                    ActivityController.this.session.notifyControllerFinished(ActivityController.this);
                    if (notifyActivityListener && ActivityController.this.parentController == null && ActivityController.this.getState() == State.DISMISSING) {
                        z2 = true;
                    }
                    ActivityController.this.setState(State.DISMISSED);
                    if (Log.isLoggable(SessionM.TAG, 4)) {
                        Log.i(SessionM.TAG, "Dismissed activity, type: " + ActivityController.this.smActivity.getActivityType());
                    }
                    if (z2) {
                        ActivityController.this.callOnDismissedListener();
                    }
                }
            });
        }
    }

    protected void callOnDismissedListener() {
        final Activity activity = getPresentingActivity();
        final SessionM smInstance = SessionM.getInstance();
        if (smInstance.getActivityListener() != null || (activity instanceof ActivityListener)) {
            this.session.getListenerHandler().post(new Runnable() {
                @Override
                public void run() {
                    ActivityListener activityListener = smInstance.getActivityListener();
                    if (activityListener != null) {
                        try {
                            activityListener.onDismissed(smInstance);
                        } catch (Throwable th) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(ActivityController.TAG, "Exception calling ActivityListener.onDismissed()", th);
                            }
                        }
                    }
                    if ((activity instanceof ActivityListener) && activity != activityListener) {
                        try {
                            ((ActivityListener) activity).onDismissed(smInstance);
                        } catch (Throwable th2) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(ActivityController.TAG, "Exception calling ActivityListener.onDismissed()", th2);
                            }
                        }
                    }
                }
            });
        }
    }

    public void prepare(final PrepareListener prepareListener) {
        if (prepareListener == null) {
            throw new NullPointerException("Prepare listener is null");
        }
        if (this.session.getSessionState() != SessionM.State.STARTED_ONLINE) {
            prepareListener.onFailure(new IllegalStateException("Session state is " + this.session.getSessionState()));
        } else if (getState() == State.LOADED_CONTENT) {
            loadWebView(this.contentRequest.getUrl(), this.contentRequest.j().B(), new LoadWebViewListener() {
                @Override
                public void onWebViewLoaded() {
                    prepareListener.onPrepared();
                }

                @Override
                public void onFailure(Throwable th) {
                    prepareListener.onFailure(th);
                }
            });
        } else {
            loadActivity(new LoadContentListener() {
                @Override
                public void onContentLoaded(String action, String str2) {
                    ActivityController.this.loadWebView(action, str2, new LoadWebViewListener() {
                        @Override
                        public void onWebViewLoaded() {
                            prepareListener.onPrepared();
                        }

                        @Override
                        public void onFailure(Throwable th) {
                            prepareListener.onFailure(th);
                        }
                    });
                }

                @Override
                public void onFailure(Throwable th) {
                    prepareListener.onFailure(th);
                }
            });
        }
    }

    private JSONObject getActivityData() {
        if (this.activityData == null) {
            this.activityData = JSONObject.create();
            if (this.session.getSessionData() != null) {
                this.activityData.put("global_data", this.session.getSessionData());
            }
            if (this.session.getMetaData() != null) {
                for (Map.Entry<String, String> entry : this.session.getMetaData().entrySet()) {
                    this.activityData.put("user[data][" + entry.getKey() + "]", entry.getValue());
                }
            }
            Activity activityContext = getActivityContext();
            View decorView = activityContext.getWindow().getDecorView();
            this.activityData.put("width", convertPixelsToDp(activityContext, decorView.getWidth()));
            this.activityData.put("height", convertPixelsToDp(activityContext, decorView.getHeight()));
            this.activityData.put("z", "" + System.currentTimeMillis());
            this.activityData.put("data", this.forecast);
        }
        return this.activityData;
    }

    @JavascriptInterface
    public void bridgeAction(final String action) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Process JavaScriptInterface command: " + action);
        }
        getActivityContext().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Method jSHandlerMethod;
                boolean z;
                if (ActivityController.this.getState() == State.DISMISSED) {
                    if (Log.isLoggable(ActivityController.TAG, 3)) {
                        Log.d(ActivityController.TAG, "Not executing JavaScriptInterface command since controller was dismissed.");
                        return;
                    }
                    return;
                }
                JSONObject jSONObjectCreate = JSONObject.create(action);
                if (jSONObjectCreate == null) {
                    Log.e(ActivityController.TAG, "Unable to parse JS JSON message for action " + action);
                    return;
                }
                String url = jSONObjectCreate.getString("handler");
                if (url != null) {
                    if (ActivityController.this.jsInterfaceListener != null) {
                        ActivityController.this.jsInterfaceListener.receivedJSInterfaceCommand(url);
                    }
                    try {
                        String str2 = "handle" + url.substring(0, 1).toUpperCase(Locale.US) + url.substring(1) + "Message";
                        Method jSHandlerMethod2 = ActivityController.this.getJSHandlerMethod(str2);
                        if (jSHandlerMethod2 == null) {
                            jSHandlerMethod = ActivityController.this.getJSHandlerMethod(str2 + "Async");
                            z = true;
                        } else {
                            jSHandlerMethod = jSHandlerMethod2;
                            z = false;
                        }
                        if (jSHandlerMethod == null) {
                            Log.e(ActivityController.TAG, "JS command handler method not found: " + url);
                            Session.getSession().logError("jsinterface-message-error", String.format(Locale.US, "invalid JavaScriptInterface action: %s", action), null);
                            return;
                        }
                        jSHandlerMethod.setAccessible(true);
                        Object objInvoke = jSHandlerMethod.invoke(ActivityController.this, jSONObjectCreate);
                        if (!z) {
                            ActivityController.this.finishMessageHandling(jSONObjectCreate, (JSONObject) objInvoke);
                        }
                        if (ActivityController.this.jsInterfaceListener != null) {
                            ActivityController.this.jsInterfaceListener.processedJSInterfaceCommand(url, objInvoke);
                            return;
                        }
                        return;
                    } catch (Throwable th) {
                        Log.e(ActivityController.TAG, "Exception processing JavaScriptInterface command " + action, th);
                        Session.getSession().logError("jsinterface-message-exception", String.format(Locale.US, "exception executing js interface message: %s", jSONObjectCreate.toString()), th);
                        return;
                    }
                }
                Log.e(ActivityController.TAG, "JavaScriptInterface command handler not specified");
                Session.getSession().logError("jsinterface-message-error", "JS command handler not specified", null);
            }
        });
    }

    private Method getJSHandlerMethod(String str) {
        for (Method method : ActivityController.class.getDeclaredMethods()) {
            if (method.getName().equals(str)) {
                return method;
            }
        }
        return null;
    }

    protected void finishMessageHandling(JSONObject jSONObject, JSONObject jSONObject2) {
        JSONObject jSONObject3 = jSONObject.getJSONObject("callback");
        if (jSONObject3 != null) {
            if (jSONObject2 == null) {
                jSONObject2 = JSONObject.create();
            }
            jSONObject2.put("_id", jSONObject3.getString("_id"));
            executeJavascript(String.format("%s(%s);", jSONObject3.getString("name"), jSONObject2.toString()));
        }
    }

    private JSONObject handleUpdateForecastMessage(JSONObject jSONObject) {
        this.session.updateSessionData(jSONObject);
        return null;
    }

    private JSONObject handleCloseMessage(JSONObject jSONObject) {
        if (isBrowserDisplayed()) {
            dismissBrowser(false);
        } else {
            dismiss();
        }
        return null;
    }

    protected void handleOpenMessageAsync(final JSONObject message) {
        String string = message.getString("url");
        if (string == null) {
            Session.getSession().logError("open-error", String.format(Locale.US, "Open message has null URL, message: %s", message.toString()), null);
            dismiss();
            return;
        }
        Session.getSession().getHttpClient().b();
        final ActivityController controller = this.session.createActivityController(new com.sessionm.api.Activity(SessionM.ActivityType.PORTAL), getActivityContext(), string);
        controller.setPresentingController(this);
        final boolean isChildController = message.getBoolean("child");
        if (isChildController) {
            controller.setParentController(this);
        }
        String[] strArr = (String[]) message.getArray("orientation", String.class);
        if (strArr != null) {
            controller.setOrientations(strArr);
        }
        if (this.sessionMActivity != null) {
            controller.prepare(new PrepareListener() {
                @Override
                public void onPrepared() {
                    ActivityController.this.getActivityContext().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            if (ActivityController.this.getState() != State.DISMISSED) {
                                ActivityController.this.finishMessageHandling(message, null);
                                if (!isChildController) {
                                    ActivityController.this.replaceDisplayContainer(controller);
                                } else {
                                    ActivityController.this.addChildDisplayContainer(controller);
                                }
                            }
                        }
                    });
                }

                @Override
                public void onFailure(Throwable th) {
                    if (ActivityController.this.getState() != State.DISMISSED) {
                        ActivityController.this.finishMessageHandling(message, null);
                    }
                }
            });
            return;
        }
        finishMessageHandling(message, null);
        if (!isChildController) {
            replaceDisplayContainer(controller);
        } else {
            addChildDisplayContainer(controller);
        }
    }

    protected void replaceDisplayContainer(ActivityController activityController) {
        dismiss(false);
        this.session.notifyControllerStarted(activityController);
        if (this.sessionMActivity != null) {
            this.sessionMActivity.pushActivityController(activityController);
        } else {
            activityController.launchDisplayContainer();
        }
    }

    protected void addChildDisplayContainer(ActivityController activityController) {
        this.session.notifyControllerStarted(activityController);
        if (this.sessionMActivity != null) {
            this.sessionMActivity.pushActivityController(activityController);
        } else {
            activityController.launchDisplayContainer();
        }
    }

    private void handleListenForInstallsMessage(JSONObject jSONObject) {
        PackageTrackingList.addPackage(getActivityContext(), jSONObject);
    }

    protected JSONObject handleBrowserMessage(JSONObject jSONObject) {
        String string = jSONObject.getString("action");
        String string2 = jSONObject.getString("url");
        if (this.sessionMActivity != null && string.equalsIgnoreCase("open") && string2 != null && string2.length() > 0) {
            presentBrowser(string2, false);
            return null;
        }
        if (this.sessionMActivity != null && string.equalsIgnoreCase("close")) {
            if (this.browserViewContainer != null) {
                removeBrowserView();
                return null;
            }
            if (Log.isLoggable(TAG, 5)) {
                Log.w(TAG, "Attempt to close browser via jsinterface but no browser was present.");
                return null;
            }
            return null;
        }
        return null;
    }

    void presentBrowser(String str, boolean z) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format("present browser with url %s: animate: %b", str, Boolean.valueOf(z)));
        }
        if (str == null) {
            str = this.lastBrowserUrl;
        }
        SessionMViewContainer sessionMViewContainer = new SessionMViewContainer(this.sessionMActivity, SessionMViewContainer.WebViewType.BROWSER, this);
        setBrowserView(sessionMViewContainer);
        sessionMViewContainer.loadUrl(str);
        this.lastBrowserUrl = str;
        ViewGroup viewGroup = sessionMViewContainer.getViewGroup();
        if (z) {
            TranslateAnimation translateAnimation = new TranslateAnimation(1, 0.0f, 1, 0.0f, 1, 1.0f, 1, 0.0f);
            translateAnimation.setDuration(500L);
            viewGroup.setLayoutAnimation(new LayoutAnimationController(translateAnimation));
        }
        this.sessionMActivity.addContentView(viewGroup, viewGroup.getLayoutParams());
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "browser presented.");
        }
    }

    @Deprecated
    private JSONObject handleGetSystemIdentifierMessage(JSONObject jSONObject) {
        String string = jSONObject.getString("type");
        String string2 = jSONObject.getString("algorithm");
        String strRetreiveDeviceId = CPIHelper.retreiveDeviceId(string, string2);
        JSONObject jSONObjectCreate = JSONObject.create();
        jSONObjectCreate.put("identifier", strRetreiveDeviceId);
        jSONObjectCreate.put("type", string);
        jSONObjectCreate.put("algorithm", string2);
        executeJavascript(String.format("GreyhoundEventDispatcher.dispatch('deviceIdentifierCallback', %s);", jSONObjectCreate.toString()));
        return null;
    }

    private JSONObject handleGetSystemIdentifiersMessage(JSONObject jSONObject) {
        JSONObject[] jSONObjectArr = (JSONObject[]) jSONObject.getArray("requestedIds", JSONObject.class);
        JSONArray jSONArray = new JSONArray();
        if (jSONObjectArr != null) {
            for (JSONObject jSONObject2 : jSONObjectArr) {
                String string = jSONObject2.getString("algorithm");
                String string2 = jSONObject2.getString("type");
                String strRetreiveDeviceId = CPIHelper.retreiveDeviceId(string2, string);
                JSONObject jSONObjectCreate = JSONObject.create();
                jSONObjectCreate.put("value", strRetreiveDeviceId);
                jSONObjectCreate.put("type", string2);
                jSONObjectCreate.put("algorithm", string);
                jSONArray.put(jSONObjectCreate.toJSONObject());
            }
        } else if (Log.isLoggable(TAG, 6)) {
            Log.e(TAG, "requestedIds not specified for getSystemIdentifiers call!");
        }
        JSONObject jSONObjectCreate2 = JSONObject.create();
        jSONObjectCreate2.put("ids", jSONArray);
        return jSONObjectCreate2;
    }

    private void handleMftMessage(JSONObject jSONObject) {
    }

    private JSONObject handleCheckInstalledMessage(JSONObject jSONObject) {
        if (isApplicationInstalled(jSONObject.getString("packageName"))) {
            executeJavascript(String.format("GreyhoundEventDispatcher.dispatch('packageInstalled',{'installed':true});", new Object[0]));
            return null;
        }
        executeJavascript(String.format("GreyhoundEventDispatcher.dispatch('packageInstalled',{'installed':false});", new Object[0]));
        return null;
    }

    private boolean isApplicationInstalled(String str) {
        List<PackageInfo> installedPackages = getActivityContext().getPackageManager().getInstalledPackages(8192);
        int size = installedPackages.size();
        for (int i = 0; i < size; i++) {
            if (str.equalsIgnoreCase(installedPackages.get(i).packageName)) {
                return true;
            }
        }
        return false;
    }

    private JSONObject handleGetCookieMessage(JSONObject jSONObject) {
        String strSubstring;
        String string;
        String string2;
        String cookie;
        if (jSONObject.has("domain")) {
            string = jSONObject.getString("domain");
            strSubstring = string.startsWith(".") ? string.substring(1) : string;
        } else {
            strSubstring = null;
            string = null;
        }
        if (jSONObject.has("path")) {
            string2 = jSONObject.getString("path");
        } else {
            string2 = "";
        }
        String string3 = jSONObject.has("name") ? jSONObject.getString("name") : null;
        String str = "http://" + strSubstring + string2;
        JSONArray jSONArray = new JSONArray();
        CookieManager cookieManager = CookieManager.getInstance();
        if (string != null && (cookie = cookieManager.getCookie(str)) != null) {
            String[] strArrSplit = cookie.split("; ");
            for (String str2 : strArrSplit) {
                String[] strArrSplit2 = str2.split("=");
                String str3 = strArrSplit2[0];
                String str4 = strArrSplit2[1];
                if (string3 == null || string3.equals(str3)) {
                    Log.d(SessionM.TAG, "Found cookie: " + str2);
                    JSONObject jSONObjectCreate = JSONObject.create();
                    jSONObjectCreate.put("domain", string);
                    jSONObjectCreate.put("path", string2);
                    jSONObjectCreate.put("value", str4);
                    jSONArray.put(jSONObjectCreate.toJSONObject());
                }
            }
        }
        JSONObject jSONObjectCreate2 = JSONObject.create();
        jSONObjectCreate2.put("cookies", jSONArray.toString());
        return jSONObjectCreate2;
    }

    private JSONObject handleUserActionMessage(JSONObject jSONObject) {
        ActivityListener.UserAction userAction;
        int i = jSONObject.getInt("code");
        JSONObject jSONObject2 = jSONObject.getJSONObject("data");
        ActivityListener.UserAction[] userActionArrValues = ActivityListener.UserAction.values();
        int length = userActionArrValues.length;
        int i2 = 0;
        while (true) {
            if (i2 >= length) {
                userAction = null;
                break;
            }
            userAction = userActionArrValues[i2];
            if (userAction.getCode() == i) {
                break;
            }
            i2++;
        }
        if (userAction == null) {
            userAction = ActivityListener.UserAction.OTHER;
            userAction.setCode(i);
        }
        HashMap map = new HashMap();
        if (jSONObject2 != null) {
            for (String str : jSONObject2.names()) {
                map.put(str, jSONObject2.getString(str));
            }
        }
        callOnUserActionListener(userAction, map);
        return null;
    }

    private void handleMakeRequestMessageAsync(final JSONObject message) {
        final String url = message.getString("url");
        if (url == null) {
            Session.getSession().logError("make-request-error", String.format(Locale.US, "Make request message has nil URL, message: %s", message.toString()), null);
            finishMessageHandling(message, null);
            return;
        }
        String string2 = message.getString("method");
        JSONObject jSONObject2 = message.getJSONObject("params");
        h requestQueue = Session.getSession().getRequestQueue();
        f fVar = new f(url, string2, jSONObject2);
        requestQueue.a(fVar, new g() {
            @Override
            public void onReplyReceived(f fVar2) {
                if (Log.isLoggable(ActivityController.TAG, 3)) {
                    Log.d(ActivityController.TAG, String.format("Finished make request for url : %s", url));
                }
                if (fVar2.h() == null) {
                    if (fVar2.j() != null) {
                        fVar2.j().B();
                    }
                    JSONObject jSONObjectS = fVar2.s();
                    if (jSONObjectS != null && jSONObjectS.has(PackageTrackingList.CPC_INFO)) {
                        ActivityController.this.handleListenForInstallsMessage(jSONObjectS);
                    }
                    ActivityController.this.finishMessageHandling(message, jSONObjectS);
                    return;
                }
                ActivityController.this.executeJavascript(String.format(Locale.US, "GreyhoundEventDispatcher.dispatch('server.error', {message: '%s', status:%d});", fVar2.h().toString(), Integer.valueOf(fVar2.getStatusCode())));
            }
        });
        requestQueue.c(fVar);
    }

    private void handleDisplayMessage(JSONObject jSONObject) {
        launchDisplayContainer();
        this.layoutParams = getViewLayoutParams(jSONObject);
        resizeView(this.layoutParams);
        executeJavascript(String.format(Locale.US, "GreyhoundEventDispatcher.dispatch('show', %s);", getActivityData().toString()));
    }

    protected void resizeView(ViewGroup.LayoutParams layoutParams) {
        getViewContainer().getViewGroup().setLayoutParams(layoutParams);
    }

    private ViewGroup.LayoutParams getViewLayoutParams(JSONObject jSONObject) {
        Activity activityContext = getActivityContext();
        String string = jSONObject.getString("vertical_alignment");
        String string2 = jSONObject.getString("horizontal_alignment");
        if (string == null || string.equalsIgnoreCase("") || jSONObject.isNull("vertical_alignment")) {
            string = "center";
        }
        if (string2 == null || string2.equalsIgnoreCase("") || jSONObject.isNull("horizontal_alignment")) {
            string2 = "center";
        }
        String string3 = jSONObject.getString("display_type");
        int i = jSONObject.getInt("horizontal_offset");
        int i2 = jSONObject.getInt("vertical_offset");
        int iIntValue = xPosFlagMap.get(string2).intValue();
        int iIntValue2 = yPosFlagMap.get(string).intValue();
        int iConvertDpToPixels = convertDpToPixels(activityContext, jSONObject.getInt("width"));
        int iConvertDpToPixels2 = convertDpToPixels(activityContext, jSONObject.getInt("height"));
        View decorView = activityContext.getWindow().getDecorView();
        if (decorView.getWidth() <= iConvertDpToPixels) {
            iConvertDpToPixels = -1;
        }
        if (decorView.getHeight() <= iConvertDpToPixels2) {
            iConvertDpToPixels2 = -1;
        }
        if (string3 != null && string3.equalsIgnoreCase("frame")) {
            FrameLayout.LayoutParams layoutParams = new FrameLayout.LayoutParams(iConvertDpToPixels, iConvertDpToPixels2);
            if (iIntValue2 == 48) {
                layoutParams.topMargin = convertDpToPixels(activityContext, i2);
            }
            if (iIntValue2 == 80) {
                layoutParams.bottomMargin = convertDpToPixels(activityContext, i2);
            }
            if (iIntValue == 3) {
                layoutParams.leftMargin = convertDpToPixels(activityContext, i);
            } else if (iIntValue == 5) {
                layoutParams.rightMargin = convertDpToPixels(activityContext, i);
            }
            layoutParams.gravity = iIntValue | iIntValue2;
            return layoutParams;
        }
        FrameLayout.LayoutParams layoutParams2 = new FrameLayout.LayoutParams(-1, -1);
        layoutParams2.gravity = 17;
        return layoutParams2;
    }

    static int convertDpToPixels(Context context, int i) {
        if (context == null || i <= 0) {
            return 0;
        }
        return (int) (context.getResources().getDisplayMetrics().density * i);
    }

    static int convertPixelsToDp(Context context, int i) {
        if (context == null || i <= 0) {
            return 0;
        }
        return (int) (i / context.getResources().getDisplayMetrics().density);
    }

    private void handlePlayMessage(JSONObject jSONObject) {
        String string = jSONObject.getString("url");
        if (string == null) {
            Session.getSession().logError("play-jsinterface-error", String.format(Locale.US, "Play message has null URL, message: %s", jSONObject.toString()), null);
        }
        Uri uri = Uri.parse(string);
        Activity activityContext = getActivityContext();
        RelativeLayout relativeLayout = new RelativeLayout(activityContext);
        VideoView videoView = new VideoView(activityContext);
        videoView.setLayoutParams(new RelativeLayout.LayoutParams(-1, -1));
        relativeLayout.setLayoutParams(new WindowManager.LayoutParams(-1));
        relativeLayout.setBackgroundColor(0);
        relativeLayout.addView(videoView, new WindowManager.LayoutParams(-1));
        final Dialog videoDialog = new Dialog(activityContext);
        videoDialog.setContentView(relativeLayout, new WindowManager.LayoutParams(-1));
        videoView.setVideoURI(uri);
        videoView.requestFocus();
        videoView.setZOrderMediaOverlay(true);
        videoView.setOnCompletionListener(new MediaPlayer.OnCompletionListener() {
            @Override
            public void onCompletion(MediaPlayer mediaPlayer) {
                ActivityController.this.executeJavascript("GreyhoundEventDispatcher.dispatch('videoisdone',{});");
                videoDialog.dismiss();
            }
        });
        videoView.setOnErrorListener(new MediaPlayer.OnErrorListener() {
            @Override
            public boolean onError(MediaPlayer mediaPlayer, int i, int i2) {
                ActivityController.this.executeJavascript("GreyhoundEventDispatcher.dispatch('videoisdone',{});");
                videoDialog.dismiss();
                return false;
            }
        });
        videoView.setOnPreparedListener(new MediaPlayer.OnPreparedListener() {
            @Override
            public void onPrepared(MediaPlayer mediaPlayer) {
                mediaPlayer.start();
            }
        });
        videoDialog.show();
    }

    public void setProvidedView(FrameLayout frameLayout) {
        this.providedViewGroup = frameLayout;
    }

    public com.sessionm.api.Activity getActivity() {
        return this.smActivity;
    }

    public void setBrowserView(SessionMViewContainer sessionMViewContainer) {
        this.browserViewContainer = sessionMViewContainer;
        if (this.browserViewContainer != null) {
            this.browserViewContainer.setListener(this);
        }
    }

    @Override
    public void onViewLoaded(SessionMViewContainer sessionMViewContainer, String str) {
        if (isBrowserDisplayed() && this.browserViewContainer == sessionMViewContainer) {
            this.lastBrowserUrl = str;
        } else {
            getActivityContext().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (ActivityController.this.getState() != State.DISMISSED) {
                        ActivityController.this.setState(State.LOADED_WEBVIEW);
                        if (ActivityController.this.loadWebViewListener != null) {
                            ActivityController.this.loadWebViewListener.onWebViewLoaded();
                            ActivityController.this.loadWebViewListener = null;
                            return;
                        } else {
                            ActivityController.this.displayView();
                            return;
                        }
                    }
                    if (Log.isLoggable(ActivityController.TAG, 3)) {
                        Log.d(ActivityController.TAG, "Cancel display due to DISMISSED state.");
                    }
                }
            });
        }
    }

    @Override
    public void onClosePressed(SessionMViewContainer sessionMViewContainer) {
        if (!isBrowserDisplayed()) {
            Log.e(TAG, "Close pressed when no browser activity was present. This shouldn't be possible", new Throwable());
        } else if (sessionMViewContainer != this.browserViewContainer) {
            Log.e(TAG, "A view other than the broswer view triggered a close.", new Throwable());
        } else {
            getActivityContext().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    ActivityController.this.dismissBrowser(false);
                }
            });
        }
    }

    @Override
    public void onFailure(SessionMViewContainer sessionMViewContainer, final Throwable error) {
        getActivityContext().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (ActivityController.this.loadWebViewListener != null) {
                    ActivityController.this.loadWebViewListener.onFailure(error);
                    ActivityController.this.loadWebViewListener = null;
                } else {
                    ActivityController.this.dismiss();
                }
            }
        });
    }

    @Override
    public void onViewLoadStarted(SessionMViewContainer sessionMViewContainer, String str) {
        JSONObject jSONObjectCreate = JSONObject.create();
        jSONObjectCreate.put("url", str);
        executeJavascript(String.format("GreyhoundEventDispatcher.dispatch('loadURL.callback', %s);", jSONObjectCreate.toJSONObject().toString()));
    }

    public void executeJavascript(String str) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format(Locale.US, "executing javascript: %s with contorller: %s", str, this));
        }
        State state = getState();
        if (getState() == State.DISMISSED || state == State.DISMISSING) {
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, "Not executing javascript since we are already dismissed/dismissing.");
            }
        } else if (this.sessionMViewContainer != null) {
            this.sessionMViewContainer.executeJavascript(str);
        } else if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Attempted to execute javascript on null webview container. Container may have been reset.");
        }
    }

    public boolean isBrowserDisplayed() {
        return this.browserViewContainer != null;
    }

    public JSInterfaceListener getJsInterfaceListener() {
        return this.jsInterfaceListener;
    }

    public void setJsInterfaceListener(JSInterfaceListener jSInterfaceListener) {
        this.jsInterfaceListener = jSInterfaceListener;
    }

    void dismissBrowser(boolean z) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format("dismissing browser with animation: %b", Boolean.valueOf(z)));
        }
        if (z) {
            TranslateAnimation translateAnimation = new TranslateAnimation(1, 0.0f, 1, 0.0f, 1, 0.0f, 1, 1.0f);
            translateAnimation.setDuration(500L);
            translateAnimation.setAnimationListener(new Animation.AnimationListener() {
                @Override
                public void onAnimationStart(Animation animation) {
                }

                @Override
                public void onAnimationRepeat(Animation animation) {
                }

                @Override
                public void onAnimationEnd(Animation animation) {
                    ActivityController.this.sessionMActivity.runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            ActivityController.this.removeBrowserView();
                        }
                    });
                }
            });
            this.browserViewContainer.getViewGroup().startAnimation(translateAnimation);
            return;
        }
        removeBrowserView();
    }

    private void removeBrowserView() {
        this.browserViewContainer.getViewGroup().setVisibility(8);
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format("Removing browser view %s", this.browserViewContainer));
        }
        removeView(this.browserViewContainer);
        this.browserViewContainer = null;
        executeJavascript("GreyhoundEventDispatcher.dispatch('browserDidClose',{});");
        this.lastBrowserUrl = null;
    }
}
