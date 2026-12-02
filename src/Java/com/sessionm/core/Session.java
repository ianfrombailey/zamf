package com.sessionm.core;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.location.Location;
import android.location.LocationManager;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.telephony.TelephonyManager;
import android.util.DisplayMetrics;
import android.util.Log;
import android.view.View;
import android.view.WindowManager;
import android.webkit.CookieSyncManager;
import android.webkit.URLUtil;
import android.widget.FrameLayout;
import com.sessionm.a.a.a;
import com.sessionm.a.b;
import com.sessionm.a.f;
import com.sessionm.a.g;
import com.sessionm.a.h;
import com.sessionm.a.i;
import com.sessionm.api.AchievementActivity;
import com.sessionm.api.AchievementData;
import com.sessionm.api.ActivityListener;
import com.sessionm.api.SessionListener;
import com.sessionm.api.SessionM;
import com.sessionm.cpi.PackageTrackingList;
import com.sessionm.cpi.UUIDFactory;
import com.sessionm.json.JSONObject;
import com.sessionm.ui.ActivityController;
import com.sessionm.ui.fragment.ActivityFragment;
import com.sessionm.ui.fragment.FragmentActivityController;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Random;
import java.util.TimeZone;
import java.util.Timer;
import java.util.TimerTask;

public class Session implements i {
    private static final int DEFAULT_ACTION_FLUSH_DELAY = 15;
    private static final long DEFAULT_SESSION_RESTART_DELAY = 60000;
    private static final int DEFAULT_SESSION_TIMEOUT_INTERVAL = 600;
    private static final String SESSIONM_APPID_METADATA_NAME = "com.sessionm.appid";
    private static final int SESSION_ENABLED = -1;
    private static final String TAG = "SessionM.Session";
    private static Session sessionSingleton;
    private boolean accessNetworkStateEnabled;
    private long actionFlushThreshold;
    private String apiKey;
    private Context appContext;
    private ContentManager contentManager;
    private String deviceId;
    private int disableStatusCode;
    private boolean expandedPresentationMode;
    private b httpClient;
    private Handler listenerHandler;
    private Map<String, String> metaData;
    private ActivityController preparedController;
    private int requestCount;
    private h requestQueue;
    private int requestTimeoutInterval;
    private boolean resetCollectsLocation;
    private boolean resetDeviceId;
    private boolean resetSessionCount;
    private boolean restartAfterStop;
    private long restartTimeThreshold;
    private volatile JSONObject sessionData;
    private volatile String sessionId;
    private Timer sessionTimer;
    private boolean skipBlacklist;
    private AchievementImpl unclaimedAchievement;
    private Activity visibleActivity;
    private boolean wifiStateEnabled;
    private final List<ActivityController> activityControllers = new ArrayList();
    private boolean portalOrientationLocked = false;
    private volatile SessionM.State sessionState = SessionM.State.STOPPED;
    private final Map<String, Action> actionCountMap = new HashMap();
    private final ArrayList<Activity> startedActivities = new ArrayList<>();
    private final List<SessionListener> sessionListeners = new ArrayList();
    private final UserImpl user = new UserImpl();
    private boolean autopresentMode = true;
    private int fragmentFrameLayoutId = -1;
    private int sessionTimeoutInterval = DEFAULT_SESSION_TIMEOUT_INTERVAL;
    private boolean sessionAutoStartEnabled = true;
    private long actionFlushDelay = 15;

    private Session() {
        this.disableStatusCode = -1;
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Instantiated Session object.");
        }
        if (Build.VERSION.SDK_INT < 8) {
            this.disableStatusCode = 5;
        }
        this.listenerHandler = new Handler(Looper.getMainLooper());
        this.httpClient = new com.sessionm.a.a.b();
    }

    public void setSessionTimeoutInterval(int i) {
        if (i <= 0) {
            i = DEFAULT_SESSION_TIMEOUT_INTERVAL;
        }
        this.sessionTimeoutInterval = i;
    }

    private void setRequestTimeoutInterval(int i) {
        this.requestTimeoutInterval = i;
        if (this.requestTimeoutInterval > 0) {
            getHttpClient().a(this.requestTimeoutInterval * 1000);
        }
    }

    public void setRestartTimeThreshold(long j) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Set session restart time threshold: " + j);
        }
        this.restartTimeThreshold = j;
    }

    public long getRestartTimeThreshold() {
        return this.restartTimeThreshold;
    }

    public void setActionFlushDelayInterval(int i) {
        if (i <= 0) {
            i = 15;
        }
        this.actionFlushDelay = i;
    }

    public boolean isSessionAutoStartEnabled() {
        return this.sessionAutoStartEnabled;
    }

    public void setSessionAutoStartEnabled(boolean z) {
        this.sessionAutoStartEnabled = z;
    }

    public synchronized void addSessionListener(SessionListener sessionListener) {
        if (sessionListener != null) {
            this.sessionListeners.add(sessionListener);
        }
    }

    public synchronized void removeSessionListener(SessionListener sessionListener) {
        if (sessionListener != null) {
            this.sessionListeners.remove(sessionListener);
        }
    }

    public static synchronized Session getSession() {
        Session session;
        if (sessionSingleton != null) {
            session = sessionSingleton;
        } else {
            sessionSingleton = new Session();
            session = sessionSingleton;
        }
        return session;
    }

    public boolean isDisabled() {
        return this.disableStatusCode != -1;
    }

    public void setEnabled() {
        this.disableStatusCode = -1;
    }

    public void setDisableStatusCode(int i) {
        this.disableStatusCode = i;
    }

    public String getApiKey() {
        return this.apiKey;
    }

    public Context getApplicationContext() {
        return this.appContext;
    }

    public b getHttpClient() {
        return this.httpClient;
    }

    private synchronized void setSessionState(final SessionM.State state) {
        if (state != this.sessionState) {
            this.sessionState = state;
            this.listenerHandler.post(new Runnable() {
                @Override
                public void run() {
                    SessionM sessionM = SessionM.getInstance();
                    Iterator it = new ArrayList(Session.this.sessionListeners).iterator();
                    while (it.hasNext()) {
                        try {
                            ((SessionListener) it.next()).onSessionStateChanged(sessionM, state);
                        } catch (Throwable th) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(SessionM.TAG, "Exception calling SessionListener.onSessionStateChanged()", th);
                            }
                        }
                    }
                    List<Activity> activities = new ArrayList<>(Session.this.startedActivities);
                    for (Activity startedActivity : activities) {
                        if (startedActivity instanceof SessionListener) {
                            try {
                                ((SessionListener) startedActivity).onSessionStateChanged(sessionM, state);
                            } catch (Throwable th2) {
                                if (Log.isLoggable(SessionM.TAG, 6)) {
                                    Log.e(SessionM.TAG, "Exception calling SessionListener.onSessionStateChanged()", th2);
                                }
                            }
                        }
                    }
                }
            });
        }
    }

    public SessionM.State getSessionState() {
        return this.sessionState;
    }

    public String getSessionId() {
        return this.sessionId;
    }

    public synchronized UserImpl getUser() {
        return this.user;
    }

    public synchronized void startSession(Context context, String str) {
        if (context == null) {
            throw new NullPointerException("Application context object is null");
        }
        SessionM.State sessionState = getSessionState();
        if (sessionState != SessionM.State.STOPPED) {
            if (Log.isLoggable(SessionM.TAG, 3)) {
                Log.d(SessionM.TAG, "Starting session - already started.");
            }
            this.restartAfterStop = sessionState == SessionM.State.STOPPING;
            return;
        }
        if (isDisabled()) {
            if (Log.isLoggable(SessionM.TAG, 3)) {
                Log.d(SessionM.TAG, "Starting session - disabled.");
            }
            processSessionFailure(this.disableStatusCode);
            return;
        }
        long remaining = this.restartTimeThreshold - System.currentTimeMillis();
        boolean thresholdPassed = remaining <= 0;
        if (!thresholdPassed) {
            if (Log.isLoggable(SessionM.TAG, 3)) {
                Log.d(SessionM.TAG, "Starting session - restart time threshold has not passed. Remaining delay: " + remaining + "ms");
            }
            processSessionFailure(4);
            return;
        }
        this.appContext = context.getApplicationContext();
        if (str == null) {
            str = getSavedApiKey();
        } else {
            saveApiKey(str);
        }
        String key = str;
        if (str == null) {
            if (Log.isLoggable(SessionM.TAG, 3)) {
                Log.d(SessionM.TAG, "Using app id specified in the manifest");
            }
            String packageName = this.appContext.getPackageName();
            ApplicationInfo applicationInfo;
            try {
                applicationInfo = this.appContext.getPackageManager().getApplicationInfo(packageName, 128);
            } catch (Throwable th) {
                Log.e(SessionM.TAG, "Error querying manifest for app id - session not started", th);
                return;
            }
            if (applicationInfo == null || applicationInfo.metaData == null) {
                return;
            }
            Object appId = applicationInfo.metaData.getString(SESSIONM_APPID_METADATA_NAME);
            if (appId == null || !(appId instanceof String)) {
                if (Log.isLoggable(SessionM.TAG, 3)) {
                    Log.d(SessionM.TAG, "App id is not specified as either startSession() parameter or in the manifest - session not started.");
                }
                return;
            }
            key = (String) appId;
        }
        if (!isValidKey(key)) {
            processSessionFailure(5);
            return;
        }
        this.apiKey = key;
        if (Log.isLoggable(SessionM.TAG, 4)) {
            Log.i(SessionM.TAG, "Starting session");
        }
        setSessionState(SessionM.State.STARTING);
        a.c(context);
        getRequestQueue();
        StatsCollector.reset();
        CookieSyncManager.createInstance(context);
        getHttpClient().getCookieStore().clear();
        f fVar = new f(f.d.SESSION_START, getDeviceInfo(), getApiKey());
        this.requestQueue.a(fVar, new InitSessionResponseHandler());
        this.requestQueue.a(this);
        this.requestQueue.c(fVar);
        rescheduleSessionTimer();
    }

    private void saveApiKey(String str) {
        try {
            SharedPreferences sharedPreferences = this.appContext.getSharedPreferences("smApiKey", 0);
            if (sharedPreferences != null) {
                SharedPreferences.Editor editorEdit = sharedPreferences.edit();
                editorEdit.putString("apiKey", str);
                editorEdit.commit();
            }
        } catch (Exception e) {
            if (Log.isLoggable(SessionM.TAG, 6)) {
                Log.e(SessionM.TAG, "Exception saving API key", e);
            }
        }
    }

    private String getSavedApiKey() {
        SharedPreferences sharedPreferences = this.appContext.getSharedPreferences("smApiKey", 0);
        if (sharedPreferences != null) {
            return sharedPreferences.getString("apiKey", null);
        }
        return null;
    }

    public void clearSavedApiKey() {
        SharedPreferences sharedPreferences = this.appContext.getSharedPreferences("smApiKey", 0);
        if (sharedPreferences != null) {
            SharedPreferences.Editor editorEdit = sharedPreferences.edit();
            editorEdit.remove("apiKey");
            editorEdit.commit();
        }
    }

    private void checkAppInstalls() {
        for (JSONObject jSONObject : PackageTrackingList.getTrackingList(getApplicationContext())) {
            if (jSONObject != null && jSONObject.getBoolean(PackageTrackingList.INSTALLED)) {
                reportAppInstall(jSONObject.getString(PackageTrackingList.PACKAGE_NAME), PackageTrackingList.convertPackageInfoToRequestParams(jSONObject));
            }
        }
    }

    private void reportAppInstall(final String packageName, JSONObject jSONObject) {
        f fVar = new f(f.d.CPI, jSONObject);
        fVar.a(new g() {
            @Override
            public void onReplyReceived(f fVar2) {
                PackageTrackingList.removePackage(Session.this.getApplicationContext(), packageName);
            }
        });
        getRequestQueue().c(fVar);
    }

    void setPortalOrientationLocked(boolean z) {
        this.portalOrientationLocked = z;
    }

    public void setSkipBlacklist(boolean z) {
        this.skipBlacklist = z;
    }

    public boolean isPortalOrientationLocked() {
        return this.portalOrientationLocked;
    }

    public Map<String, String> getMetaData() {
        return this.metaData;
    }

    public void setMetaData(Map<String, String> map) {
        if (map != null) {
            this.metaData = new HashMap(map);
        } else {
            this.metaData = null;
        }
        if (Log.isLoggable(SessionM.TAG, 3)) {
            Log.d(SessionM.TAG, "Set meta data: " + map);
        }
    }

    public void setMetaData(String str, String str2) {
        if (str == null || str2 == null) {
            throw new NullPointerException();
        }
        if (this.metaData == null) {
            this.metaData = new HashMap();
        }
        this.metaData.put(str, str2);
        if (Log.isLoggable(SessionM.TAG, 3)) {
            Log.d(SessionM.TAG, "Set meta data, key: " + str + ", value: " + str2);
        }
    }

    public JSONObject getSessionData() {
        return this.sessionData;
    }

    class SessionEndTimerTask extends TimerTask {
        SessionEndTimerTask() {
        }

        @Override
        public void run() {
            Session.this.stopSession();
        }
    }

    private synchronized void rescheduleSessionTimer() {
        if (getCurrentActivityController() == null && this.visibleActivity == null && getSessionState().isStarted()) {
            cancelSessionTimer();
            this.sessionTimer = new Timer();
            this.sessionTimer.schedule(new SessionEndTimerTask(), this.sessionTimeoutInterval * 1000);
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, "Started session timer, " + this.sessionTimeoutInterval + " seconds");
            }
        }
    }

    private synchronized void cancelSessionTimer() {
        if (this.sessionTimer != null) {
            this.sessionTimer.cancel();
            this.sessionTimer = null;
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, "Cancelled session timer");
            }
        }
    }

    public synchronized void stopSession() {
        if (getSessionState().isStarted()) {
            if (Log.isLoggable(SessionM.TAG, 4)) {
                Log.i(SessionM.TAG, "Stopping session.");
            }
            setSessionState(SessionM.State.STOPPING);
            cancelSessionTimer();
            this.contentManager.cancelLoading();
            ActivityController currentActivityController = getCurrentActivityController();
            if (currentActivityController != null) {
                currentActivityController.dismiss();
            }
            HashMap map = new HashMap();
            g gVar = new g() {
                @Override
                public void onReplyReceived(f fVar) {
                    synchronized (Session.this) {
                        Session.this.sessionId = null;
                        Session.this.apiKey = null;
                        Session.this.metaData = null;
                        Session.this.unclaimedAchievement = null;
                        Session.this.preparedController = null;
                        Session.this.actionFlushThreshold = 0L;
                        Session.this.resetRequestCount();
                        Session.this.user.update(null);
                        Session.this.setSessionState(SessionM.State.STOPPED);
                        if (fVar.h() == null) {
                            if (Log.isLoggable(SessionM.TAG, 4)) {
                                Log.i(SessionM.TAG, "Session stopped");
                            }
                        } else if (Log.isLoggable(SessionM.TAG, 4)) {
                            Log.d(SessionM.TAG, "Session stopped with error", fVar.h());
                        }
                        Session.this.getRequestQueue().b(Session.this);
                        if (Session.this.restartAfterStop) {
                            Session.this.restartAfterStop = false;
                            Session.this.startSession(Session.this.getApplicationContext(), null);
                        }
                    }
                }
            };
            if (hasPendingEvents()) {
                sendActionRequest(true, true, gVar);
            } else {
                map.put("_method", "delete");
                f fVar = new f(f.d.SESSION_END, map);
                this.requestQueue.a(fVar, gVar);
                this.requestQueue.c(fVar);
            }
        }
    }

    public synchronized void onActivityStart(Activity activity) {
        this.startedActivities.add(activity);
        if (this.expandedPresentationMode) {
            openPresentationWindow(activity);
        }
    }

    public synchronized void onActivityResume(Activity activity) {
        if (!this.expandedPresentationMode) {
            openPresentationWindow(activity);
        }
    }

    public synchronized void onActivityPause(Activity activity) {
        if (!this.expandedPresentationMode) {
            closePresentationWindow(activity);
        }
        sendActionRequest(false, false, null);
    }

    public synchronized void onActivityStop(Activity activity) {
        this.startedActivities.remove(activity);
        if (this.expandedPresentationMode) {
            closePresentationWindow(activity);
        }
    }

    public synchronized Activity getVisibleActivity() {
        return this.visibleActivity;
    }

    private void openPresentationWindow(Activity activity) {
        cancelSessionTimer();
        if (isSessionAutoStartEnabled()) {
            startSession(activity, null);
        }
        this.visibleActivity = activity;
        processAvailableAchievement(null);
    }

    private void closePresentationWindow(Activity activity) {
        ActivityController currentActivityController = getCurrentActivityController();
        if (currentActivityController != null && currentActivityController.getActivityContext() == activity && !currentActivityController.getActivity().isAndroidActivity()) {
            currentActivityController.dismiss();
        }
        if (activity == this.visibleActivity) {
            this.visibleActivity = null;
        }
        rescheduleSessionTimer();
    }

    private Activity getPresentingActivity(com.sessionm.api.Activity activity, Object... objArr) {
        Activity activity2;
        if (!isExpandedPresentationMode() || objArr == null || objArr.length <= 0 || !(objArr[0] instanceof Activity)) {
            activity2 = null;
        } else if (this.startedActivities.contains((Activity) objArr[0])) {
            activity2 = (Activity) objArr[0];
        } else {
            if (Log.isLoggable(SessionM.TAG, 6)) {
                Log.e(SessionM.TAG, "Provided activity was not started, aborting presentation.");
            }
            activity2 = null;
        }
        if (getSessionState() != SessionM.State.STARTED_ONLINE) {
            return null;
        }
        if (this.user.isOptedOut() && !activity.isAndroidActivity()) {
            return null;
        }
        if (!(this.visibleActivity == null && activity2 == null) && isNetworkAvailable()) {
            return this.visibleActivity;
        }
        return null;
    }

    public synchronized boolean presentAdvertisement() {
        boolean z = false;
        ActivityController currentActivityController = getCurrentActivityController();
        if (currentActivityController != null) {
            if (currentActivityController.isInForeground()) {
                return z;
            }
            currentActivityController.dismiss();
        }
        if (this.preparedController != null) {
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, "Found prepared controller using that.");
            }
            Activity presentingActivity = getPresentingActivity(new com.sessionm.api.Activity(SessionM.ActivityType.PORTAL), new Object[0]);
            startActivityController(this.preparedController, presentingActivity);
            this.preparedController = null;
            z = true;
        }
        return z;
    }

    public synchronized void presentActivity(com.sessionm.api.Activity activity, Object... objArr) {
        FrameLayout providedView = null;
        SessionM.ActivityType activityType = activity.getActivityType();
        Activity presentingActivity = getPresentingActivity(activity, objArr);
        if (presentingActivity == null) {
            notifyActivityUnavailable(presentingActivity);
            return;
        }
        ActivityController controller = getCurrentActivityController();
        if (controller != null) {
            if (!activity.isAndroidActivity() && controller.isInForeground()) {
                notifyActivityUnavailable(presentingActivity);
                return;
            }
            controller.dismiss();
        }
        if (Log.isLoggable(SessionM.TAG, 4)) {
            Log.i(SessionM.TAG, "Presenting activity, type: " + activityType + ", presenting Android activity: " + presentingActivity);
        }
        if (activityType == SessionM.ActivityType.PORTAL) {
            String url;
            if (objArr == null || objArr.length <= 0) {
                url = null;
            } else if (objArr[0] instanceof String) {
                url = (String) objArr[0];
            } else if (objArr.length > 1 && objArr[1] instanceof String) {
                url = (String) objArr[1];
            } else {
                url = null;
            }
            if (url == null || !URLUtil.isValidUrl(url)) {
                String defaultPath = String.format(Locale.US, "apps/%s/portal?z=%d", getApiKey(), Long.valueOf(System.currentTimeMillis()));
                String path = url;
                if (url == null || url.length() == 0) {
                    path = defaultPath;
                }
                url = String.format("%s/%s", Config.getInstance().getValue(Config.PORTAL_SERVER_URL), path);
            }
            controller = createActivityController(activity, presentingActivity, url);
        } else if (activityType == SessionM.ActivityType.ACHIEVEMENT) {
            if (this.unclaimedAchievement == null) {
                notifyActivityUnavailable(presentingActivity);
                return;
            }
            JSONObject forecast = this.unclaimedAchievement.toJSONObject();
            controller = createActivityController(activity, presentingActivity, forecast.getString(AchievementImpl.ACHIEVEMENT_PRELOAD_URL));
            controller.setForecast(forecast);
            SessionM sessionM = SessionM.getInstance();
            ActivityListener activityListener = sessionM.getActivityListener();
            if (activityListener != null) {
                try {
                    providedView = activityListener.viewGroupForActivity(sessionM);
                } catch (Throwable th) {
                    if (Log.isLoggable(SessionM.TAG, 6)) {
                        Log.e(SessionM.TAG, "Exception calling ActivityListener.viewGroupForActivity()", th);
                    }
                }
            }
            if ((presentingActivity instanceof ActivityListener) && presentingActivity != activityListener) {
                try {
                    providedView = ((ActivityListener) presentingActivity).viewGroupForActivity(sessionM);
                } catch (Throwable th2) {
                    if (Log.isLoggable(SessionM.TAG, 6)) {
                        Log.e(SessionM.TAG, "Exception calling ActivityListener.viewGroupForActivity()", th2);
                    }
                }
            }
            controller.setProvidedView(providedView);
        } else if (activityType == SessionM.ActivityType.INTRODUCTION) {
            controller = createActivityController(activity, presentingActivity, String.format("%s/%s", Config.getInstance().getValue(Config.PORTAL_SERVER_URL), String.format(Locale.US, "apps/%s/welcome?z=%d", getApiKey(), Long.valueOf(System.currentTimeMillis()))));
        }
        startActivityController(controller, presentingActivity);
    }

    public void startActivityController(ActivityController activityController, final Activity presentingActivity) {
        final com.sessionm.api.Activity activity = activityController.getActivity();
        activityController.setStateChangeListener(new ActivityController.StateChangeListener() {
            @Override
            public void onStateChange(ActivityController activityController2, ActivityController.State state) {
                synchronized (Session.this) {
                    if (activity.getActivityType() == SessionM.ActivityType.ACHIEVEMENT && (state == ActivityController.State.PRESENTED || state == ActivityController.State.UNPRESENTABLE)) {
                        Session.this.notifyUnclaimedAchievementPresented();
                    }
                }
                if (state == ActivityController.State.UNPRESENTABLE && !activity.isAndroidActivity()) {
                    activityController2.dismiss();
                    Session.this.listenerHandler.post(new Runnable() {
                        @Override
                        public void run() {
                            SessionM sessionM = SessionM.getInstance();
                            ActivityListener activityListener = sessionM.getActivityListener();
                            if (activityListener != null) {
                                try {
                                    activityListener.onUnavailable(sessionM);
                                } catch (Throwable th) {
                                    if (Log.isLoggable(SessionM.TAG, 6)) {
                                        Log.e(SessionM.TAG, "Exception calling ActivityListener.onUnavailable()", th);
                                    }
                                }
                            }
                            if ((presentingActivity instanceof ActivityListener) && presentingActivity != activityListener) {
                                try {
                                    ((ActivityListener) presentingActivity).onUnavailable(sessionM);
                                } catch (Throwable th2) {
                                    if (Log.isLoggable(SessionM.TAG, 6)) {
                                        Log.e(SessionM.TAG, "Exception calling ActivityListener.onUnavailable()", th2);
                                    }
                                }
                            }
                        }
                    });
                }
            }
        });
        notifyControllerStarted(activityController);
        activityController.present();
    }

    public void notifyUnclaimedAchievementPresented() {
        if (this.unclaimedAchievement == null) {
            Log.e(TAG, "Unclaimed achievement was null and was presented");
        } else {
            this.unclaimedAchievement.setState(AchievementImpl.AchievementState.PRESENTED);
            this.unclaimedAchievement = null;
        }
    }

    @SuppressLint({"NewApi"})
    public ActivityController createActivityController(com.sessionm.api.Activity activity, Activity activity2, Object... objArr) {
        if (this.fragmentFrameLayoutId != -1) {
            if (Build.VERSION.SDK_INT < 11) {
                this.fragmentFrameLayoutId = -1;
                Log.w(TAG, "Disabling fragment presentation for OS versions below 11");
            } else {
                View viewFindViewById = activity2.findViewById(this.fragmentFrameLayoutId);
                if (!(viewFindViewById instanceof FrameLayout)) {
                    this.fragmentFrameLayoutId = -1;
                    Log.e(TAG, "Fragment FrameLayout ID does not identify FrameLayout instance (" + viewFindViewById + "). Using non-Fragment based presentation instead.");
                }
            }
        }
        if (this.fragmentFrameLayoutId == -1) {
            String str = null;
            if (objArr.length >= 1) {
                str = (String) objArr[0];
            }
            return new ActivityController(activity, activity2, str);
        }
        ActivityFragment activityFragment = new ActivityFragment();
        Bundle bundle = new Bundle();
        bundle.putString(ActivityFragment.ACTIVITY_TYPE_ARG_KEY, activity.getActivityType().name());
        if (objArr != null && objArr.length > 0) {
            if (objArr[0] instanceof String) {
                bundle.putString(ActivityFragment.URL_ARG_KEY, (String) objArr[0]);
            } else if (objArr[0] instanceof JSONObject) {
                bundle.putString(ActivityFragment.JSON_DATA_ARG_KEY, ((JSONObject) objArr[0]).toString());
            }
        }
        activityFragment.setArguments(bundle);
        FragmentActivityController activityController = activityFragment.getActivityController(this.visibleActivity);
        activityController.setFragmentFrameLayoutId(this.fragmentFrameLayoutId);
        return activityController;
    }

    public synchronized void dismissActivity() {
        ActivityController currentActivityController;
        if (getSessionState() == SessionM.State.STARTED_ONLINE && (currentActivityController = getCurrentActivityController()) != null) {
            currentActivityController.dismiss();
        }
    }

    public synchronized void notifyControllerStarted(ActivityController activityController) {
        if (this.activityControllers.contains(activityController)) {
            Log.e(TAG, "Internal error: ActivityController has already been started");
        } else {
            cancelSessionTimer();
            this.activityControllers.add(activityController);
        }
    }

    public synchronized void notifyControllerFinished(ActivityController activityController) {
        this.activityControllers.remove(activityController);
        rescheduleSessionTimer();
    }

    public synchronized ActivityController getCurrentActivityController() {
        return this.activityControllers.size() > 0 ? this.activityControllers.get(this.activityControllers.size() - 1) : null;
    }

    private synchronized void sendActionRequest(boolean z, boolean z2, g gVar) {
        long jCurrentTimeMillis = System.currentTimeMillis();
        if (hasPendingEvents() && (jCurrentTimeMillis > this.actionFlushThreshold || z)) {
            HashMap map = new HashMap();
            for (String str : this.actionCountMap.keySet()) {
                map.put(String.format(Locale.US, "e[%s]", str), String.format(Locale.US, "%d", Integer.valueOf(this.actionCountMap.get(str).getCount())));
                if (z2) {
                    map.put("session[end]", "1");
                }
            }
            this.actionCountMap.clear();
            f fVar = new f(f.d.ACTION, map);
            if (gVar != null) {
                this.requestQueue.a(fVar, gVar);
            }
            this.requestQueue.c(fVar);
            this.actionFlushThreshold = System.currentTimeMillis() + (this.actionFlushDelay * 1000);
        }
    }

    public synchronized boolean hasPendingEvents() {
        return this.actionCountMap.size() > 0;
    }

    public synchronized boolean logAction(String str) {
        boolean zProcessAvailableAchievement = false;
        if (!isDisabled() && str != null && str.length() != 0) {
            if (Log.isLoggable(SessionM.TAG, 4)) {
                Log.i(SessionM.TAG, "Log action " + str);
            }
            rescheduleSessionTimer();
            incrementCountForAction(str);
            AchievementImpl achievementImplDecrementDistance = decrementDistance(str, 1);
            if (achievementImplDecrementDistance != null) {
                sendActionRequest(true, false, null);
                zProcessAvailableAchievement = processAvailableAchievement(achievementImplDecrementDistance);
            }
        }
        return zProcessAvailableAchievement;
    }

    public void incrementCountForAction(String str) {
        Action action = this.actionCountMap.get(str);
        boolean z = getClosestAchievement(str) != null;
        if (action == null) {
            action = new Action(str);
            this.actionCountMap.put(str, action);
        } else {
            action.increment();
        }
        action.setIsKnown(z);
    }

    private class InitSessionResponseHandler extends g {
        private InitSessionResponseHandler() {
        }

        @Override
        public void onReplyReceived(f fVar) {
            String strB = null;
            if (fVar.j() != null) {
                strB = fVar.j().B();
            }
            int statusCode = fVar.getStatusCode();
            if (Log.isLoggable(Session.TAG, 3)) {
                Log.d(Session.TAG, "Session start response: " + strB + ", HTTP code: " + statusCode);
            }
            if (statusCode != 0 && statusCode != -1 && !fVar.i()) {
                if (statusCode == 406) {
                    Session.this.processSessionFailure(2);
                    return;
                } else {
                    Session.this.setSessionRestartThreshold();
                    Session.this.processSessionFailure(4);
                    return;
                }
            }
            Throwable thH = fVar.h();
            JSONObject jSONObjectS = fVar.s();
            if (thH == null) {
                if (jSONObjectS == null) {
                    Session.this.setSessionRestartThreshold();
                    Session.this.processSessionFailure(4);
                    return;
                }
                Session.this.sessionId = jSONObjectS.getString(PackageTrackingList.TRANSACTION_ID);
                if (Session.this.sessionId == null || Session.this.sessionId.length() == 0) {
                    Log.e(SessionM.TAG, "Session start response did not contain a session id.");
                    Session.this.setSessionRestartThreshold();
                    Session.this.processSessionFailure(4);
                    return;
                }
                Session.this.portalOrientationLocked = jSONObjectS.getBoolean("portal_orientation_locked");
                Session.this.saveDeviceID(jSONObjectS.getString(Config.KEY_SESSIONM_UUID));
                Session.this.setSessionTimeoutInterval(jSONObjectS.getInt("session_timeout"));
                Session.this.setRequestTimeoutInterval(jSONObjectS.getInt("max_process_request_time"));
                Session.this.setActionFlushDelayInterval(jSONObjectS.getInt("action_flush_delay"));
                Session.this.setSessionState(SessionM.State.STARTED_ONLINE);
                if (Log.isLoggable(SessionM.TAG, 4)) {
                    Log.i(SessionM.TAG, "Session started successfully");
                }
                Session.this.checkAppInstalls();
                return;
            }
            if (Log.isLoggable(SessionM.TAG, 4)) {
                Log.i(SessionM.TAG, "Session start failure. Network error: " + thH);
            }
            Session.this.processSessionFailure(0);
        }
    }

    private void setSessionRestartThreshold() {
        long jNextFloat = (long) (new Random().nextFloat() * 60000.0f);
        long jCurrentTimeMillis = System.currentTimeMillis() + jNextFloat;
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Session restart threshold delay: " + jNextFloat + "ms");
        }
        setRestartTimeThreshold(jCurrentTimeMillis);
    }

    private synchronized void processSessionFailure(final int code) {
        setSessionState(SessionM.State.STOPPED);
        if (code == 3 || code == 2 || code == 5) {
            this.disableStatusCode = code;
        }
        this.listenerHandler.post(new Runnable() {
            @Override
            public void run() {
                SessionM sessionM = SessionM.getInstance();
                Iterator it = new ArrayList(Session.this.sessionListeners).iterator();
                while (it.hasNext()) {
                    try {
                        ((SessionListener) it.next()).onSessionFailed(sessionM, code);
                    } catch (Throwable th) {
                        if (Log.isLoggable(SessionM.TAG, 6)) {
                            Log.e(SessionM.TAG, "Exception calling SessionListener.onSessionFailed()", th);
                        }
                    }
                }
                List<Activity> activities = new ArrayList<>(Session.this.startedActivities);
                for (Activity startedActivity : activities) {
                    if (startedActivity instanceof SessionListener) {
                        try {
                            ((SessionListener) startedActivity).onSessionFailed(sessionM, code);
                        } catch (Throwable th2) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(SessionM.TAG, "Exception calling SessionListener.onSessionFailed()", th2);
                            }
                        }
                    }
                }
            }
        });
    }

    private boolean deviceSupportsFlash() {
        try {
            return this.appContext.getPackageManager().getApplicationInfo("com.adobe.flashplayer", 0) != null;
        } catch (PackageManager.NameNotFoundException e) {
            return false;
        }
    }

    private Map<String, String> getDeviceInfo() {
        String str;
        HashMap map = new HashMap();
        PackageManager packageManager = this.appContext.getPackageManager();
        int iCheckPermission = packageManager.checkPermission("android.permission.ACCESS_NETWORK_STATE", this.appContext.getPackageName());
        int iCheckPermission2 = packageManager.checkPermission("android.permission.ACCESS_COARSE_LOCATION", this.appContext.getPackageName());
        int iCheckPermission3 = packageManager.checkPermission("android.permission.ACCESS_FINE_LOCATION", this.appContext.getPackageName());
        int iCheckPermission4 = packageManager.checkPermission("android.permission.ACCESS_WIFI_STATE", this.appContext.getPackageName());
        TelephonyManager telephonyManager = (TelephonyManager) this.appContext.getSystemService(Context.TELEPHONY_SERVICE);
        if (telephonyManager != null) {
            map.put("device[isocountrycode]", telephonyManager.getNetworkCountryIso() == null ? "unknown" : telephonyManager.getNetworkOperatorName());
            map.put("device[carriername]", telephonyManager.getNetworkOperatorName() == null ? "unknown" : telephonyManager.getNetworkOperatorName());
            map.put("device[networkoperator]", telephonyManager.getNetworkOperator() == null ? "unknown" : telephonyManager.getNetworkOperator());
        } else {
            map.put("device[isocountrycode]", "unknown");
            map.put("device[carriername]", "unknown");
            map.put("device[networkoperator]", "unknown");
        }
        String connectionType = "unknown";
        if (iCheckPermission == 0) {
            connectionType = getConnectionType();
            str = "" + ",android.permission.ACCESS_NETWORK_STATE";
            this.accessNetworkStateEnabled = true;
        } else {
            if (Log.isLoggable(TAG, 5)) {
                Log.w(TAG, String.format("ACCESS_NETWORK_STATE permissions are not defined in the manifest. Unable to determine connection type.", new Object[0]));
            }
            str = "";
        }
        map.put("device[countrycode]", String.valueOf(this.appContext.getResources().getConfiguration().mcc));
        String str2 = this.appContext.getApplicationInfo().packageName;
        map.put("device[packagename]", str2);
        map.put("device[connection]", connectionType);
        WindowManager windowManager = (WindowManager) this.appContext.getSystemService(Context.WINDOW_SERVICE);
        DisplayMetrics displayMetrics = new DisplayMetrics();
        windowManager.getDefaultDisplay().getMetrics(displayMetrics);
        String str3 = String.format("%sx%s", String.valueOf(displayMetrics.widthPixels), String.valueOf(displayMetrics.heightPixels));
        String sDKVersion = getSDKVersion();
        String deviceID = getDeviceID();
        if (deviceID != null) {
            map.put("device[login]", deviceID);
        } else {
            map.put("device[transaction_id]", UUIDFactory.getDeviceUUID(this.appContext));
        }
        String displayName = TimeZone.getDefault().getDisplayName(true, 1);
        map.put("device[supportsflash]", String.valueOf(deviceSupportsFlash()));
        map.put("device[screen]", str3);
        map.put("device[density]", String.valueOf(this.appContext.getResources().getDisplayMetrics().density));
        map.put("device[brand]", Util.getBrand());
        map.put("device[platform]", "android");
        map.put("device[model]", Util.getModel());
        map.put("device[version]", Build.VERSION.INCREMENTAL);
        map.put("device[manufacturer]", Build.MANUFACTURER);
        map.put("device[buildId]", Build.DISPLAY);
        map.put("device[platform_version]", "" + Build.VERSION.SDK_INT);
        map.put("device[sdkVersion]", sDKVersion);
        map.put("device[locale]", Locale.getDefault().toString());
        map.put("device[timezone]", displayName);
        map.put("device[pid]", "" + Process.myPid());
        map.put("sc", "" + getSessionCount());
        try {
            map.put("device[app_version]", packageManager.getPackageInfo(str2, 0).versionName);
            String installerPackageName = packageManager.getInstallerPackageName(str2);
            if (installerPackageName == null) {
                installerPackageName = "unknown";
            }
            map.put("device[app_installer]", installerPackageName);
        } catch (PackageManager.NameNotFoundException e) {
        }
        if (this.skipBlacklist) {
            map.put("device[skip_blacklist]", "true");
        }
        String strSubstring = iCheckPermission2 == 0 ? str + ",android.permission.ACCESS_COARSE_LOCATION" : str;
        if (iCheckPermission3 == 0) {
            strSubstring = strSubstring + ",android.permission.ACCESS_FINE_LOCATION";
        }
        if (iCheckPermission4 == 0) {
            strSubstring = strSubstring + ",android.permission.ACCESS_WIFI_STATE";
            this.wifiStateEnabled = true;
        }
        String[] formattedLocationString = getFormattedLocationString(iCheckPermission2, iCheckPermission3);
        if (formattedLocationString != null && formattedLocationString.length > 1) {
            map.put("device[latitude]", formattedLocationString[0]);
            map.put("device[longitude]", formattedLocationString[1]);
        }
        if (strSubstring.startsWith(",")) {
            strSubstring = strSubstring.substring(1);
        }
        map.put("device[permissions]", strSubstring);
        if (isUnityEnvironment()) {
            map.put("device[unity_sdk]", "1");
        }
        Map<String, String> metaData = getMetaData();
        if (metaData != null) {
            for (Map.Entry<String, String> entry : metaData.entrySet()) {
                map.put("user[data][" + entry.getKey() + "]", entry.getValue());
            }
        }
        return map;
    }

    private boolean isUnityEnvironment() {
        try {
            Class.forName("com.unity3d.player.UnityPlayerActivity");
            return true;
        } catch (ClassNotFoundException e) {
            return false;
        }
    }

    private String getConnectionType() {
        NetworkInfo activeNetworkInfo = ((ConnectivityManager) this.appContext.getSystemService(Context.CONNECTIVITY_SERVICE)).getActiveNetworkInfo();
        if (activeNetworkInfo != null && activeNetworkInfo.isConnectedOrConnecting()) {
            if (activeNetworkInfo.getType() == 1) {
                return "wifi";
            }
            if (activeNetworkInfo.getType() == 0) {
                return activeNetworkInfo.getSubtypeName();
            }
            return "connection_type_" + activeNetworkInfo.getType();
        }
        return "unknown";
    }

    private String[] getFormattedLocationString(int i, int i2) {
        Location lastKnownLocation;
        if (!collectsLocation()) {
            return null;
        }
        LocationManager locationManager = (LocationManager) this.appContext.getSystemService(Context.LOCATION_SERVICE);
        boolean z = i == 0;
        boolean z2 = i2 == 0;
        if (z || z2) {
            Location lastKnownLocation2 = locationManager.getLastKnownLocation("network");
            lastKnownLocation = (lastKnownLocation2 == null && z2) ? locationManager.getLastKnownLocation("gps") : lastKnownLocation2;
        } else {
            if (Log.isLoggable(TAG, 5)) {
                Log.w(TAG, String.format("Location permissions are not defined in the manifest.", new Object[0]));
            }
            lastKnownLocation = null;
        }
        return lastKnownLocation != null ? new String[]{String.valueOf(lastKnownLocation.getLatitude()), String.valueOf(lastKnownLocation.getLongitude())} : null;
    }

    public String getDeviceID() {
        if (this.resetDeviceId) {
            this.deviceId = null;
            try {
                SharedPreferences.Editor editorEdit = this.appContext.getSharedPreferences(Config.UUID_FILE, 0).edit();
                editorEdit.clear();
                editorEdit.commit();
                this.resetDeviceId = false;
                return null;
            } catch (Exception e) {
                if (!Log.isLoggable(SessionM.TAG, 6)) {
                    return null;
                }
                Log.e(SessionM.TAG, "Exception resetting device ID", e);
                return null;
            }
        }
        if (this.deviceId != null) {
            return this.deviceId;
        }
        if (this.appContext != null) {
            this.deviceId = this.appContext.getSharedPreferences(Config.UUID_FILE, 0).getString(Config.KEY_SESSIONM_UUID, null);
        }
        return this.deviceId;
    }

    private void saveDeviceID(String str) {
        if (this.deviceId == null && str != null && str.length() > 0) {
            this.deviceId = str;
            try {
                SharedPreferences.Editor editorEdit = this.appContext.getSharedPreferences(Config.UUID_FILE, 0).edit();
                editorEdit.putString(Config.KEY_SESSIONM_UUID, str);
                editorEdit.commit();
            } catch (Exception e) {
                if (Log.isLoggable(SessionM.TAG, 6)) {
                    Log.e(SessionM.TAG, "Exception saving device ID", e);
                }
            }
        }
    }

    public void resetDeviceID() {
        this.resetDeviceId = true;
    }

    public void resetSesssionCount() {
        this.resetSessionCount = true;
    }

    public int getSessionCount() {
        try {
            SharedPreferences sharedPreferences = this.appContext.getSharedPreferences(Config.SESSION_STAT_FILE, 0);
            int i = sharedPreferences.getInt(Config.SESSION_START_KEY, 0);
            SharedPreferences.Editor editorEdit = sharedPreferences.edit();
            if (this.resetSessionCount) {
                editorEdit.clear();
                this.resetSessionCount = false;
                editorEdit.commit();
                i = 0;
            }
            editorEdit.putInt(Config.SESSION_START_KEY, i + 1);
            editorEdit.commit();
            return i;
        } catch (Exception e) {
            if (Log.isLoggable(SessionM.TAG, 6)) {
                Log.e(SessionM.TAG, "Exception getting/setting count", e);
            }
            return 0;
        }
    }

    private AchievementImpl getAchievement(String str) {
        AchievementImpl achievementImpl = null;
        for (AchievementImpl achievementImpl2 : getUser().getAchievements()) {
            if (!achievementImpl2.getAchievementId().equals(str)) {
                achievementImpl2 = achievementImpl;
            }
            achievementImpl = achievementImpl2;
        }
        return achievementImpl;
    }

    public synchronized void updateSessionData(JSONObject jSONObject) {
        boolean z;
        AchievementImpl achievementImpl = null;
        if (Log.isLoggable(SessionM.TAG, 3)) {
            Log.d(SessionM.TAG, "Updating session state");
        }
        if (jSONObject.has("ad_forecast_global")) {
            this.sessionData = jSONObject.getJSONObject("ad_forecast_global");
        }
        JSONObject jSONObject2 = jSONObject.getJSONObject("player");
        if (jSONObject2 != null) {
            this.user.update(jSONObject2);
        }
        JSONObject[] jSONObjectArr = (JSONObject[]) jSONObject.getArray("ad_forecast", JSONObject.class);
        if (jSONObjectArr != null) {
            String string = jSONObject.getString("update_strategy");
            if (string != null && !string.equals("update")) {
                if (Log.isLoggable(TAG, 3)) {
                    Log.d(TAG, "Cleared activity forecast");
                }
                getUser().getAchievements().clear();
            }
            int length = jSONObjectArr.length;
            int i = 0;
            while (i < length) {
                JSONObject jSONObject3 = jSONObjectArr[i];
                AchievementImpl achievement = getAchievement(jSONObject3.getString(AchievementImpl.ACHIEVEMENT_ID));
                if (achievement != null) {
                    getUser().getAchievements().remove(achievement);
                }
                AchievementImpl achievementImpl2 = new AchievementImpl(jSONObject3);
                if (achievementImpl2.isValid()) {
                    getUser().getAchievements().add(achievementImpl2);
                    String action = achievementImpl2.getAction();
                    if (Log.isLoggable(TAG, 3)) {
                        Log.d(TAG, "Updated forecast for action: " + action + ", forecast: " + jSONObject3);
                    }
                    if (!achievementImpl2.isNewlyEarned() && (achievementImpl2.getState() != AchievementImpl.AchievementState.UNCLAIMED || achievementImpl != null)) {
                        achievementImpl2 = achievementImpl;
                    }
                } else {
                    achievementImpl2 = achievementImpl;
                }
                i++;
                achievementImpl = achievementImpl2;
            }
            Iterator<String> it = this.actionCountMap.keySet().iterator();
            boolean z2 = false;
            while (true) {
                if (!it.hasNext()) {
                    z = z2;
                    break;
                }
                String next = it.next();
                Action action2 = this.actionCountMap.get(next);
                if (action2.isKnown() || getClosestAchievement(next) == null) {
                    z = z2;
                } else {
                    action2.setIsKnown(true);
                    AchievementImpl achievementImplDecrementDistance = decrementDistance(next, action2.getCount());
                    z = achievementImplDecrementDistance != null;
                    if (z) {
                        sendActionRequest(true, false, null);
                        processAvailableAchievement(achievementImplDecrementDistance);
                        break;
                    }
                }
                z2 = z;
            }
            if (!z && achievementImpl != null) {
                processAvailableAchievement(achievementImpl);
            }
            if (jSONObjectArr.length > 0) {
                this.contentManager.loadContent(getUser().getAchievements());
            }
        }
    }

    public AchievementImpl decrementDistance(String str, int i) {
        AchievementImpl closestAchievement = getClosestAchievement(str);
        if (closestAchievement != null && closestAchievement.decrementDistance(i)) {
            return closestAchievement;
        }
        return null;
    }

    public AchievementImpl getClosestAchievement(String str) {
        AchievementImpl achievementImpl = null;
        if (getUser() != null && str != null) {
            for (AchievementImpl achievementImpl2 : this.user.getAchievements()) {
                if (achievementImpl2.getDistance() <= 0 || !achievementImpl2.getAction().equals(str) || (achievementImpl != null && achievementImpl2.getDistance() >= achievementImpl.getDistance())) {
                    achievementImpl2 = achievementImpl;
                }
                achievementImpl = achievementImpl2;
            }
        }
        return achievementImpl;
    }

    public synchronized AchievementData getUnclaimedAchievement() {
        return this.unclaimedAchievement;
    }

    private synchronized void setUnclaimedAchievement(AchievementImpl achievementImpl) {
        if (!this.user.isOptedOut() && (achievementImpl == null || !achievementImpl.equals(this.unclaimedAchievement))) {
            this.unclaimedAchievement = achievementImpl;
            this.listenerHandler.post(new Runnable() {
                @Override
                public void run() {
                    SessionM sessionM = SessionM.getInstance();
                    Iterator it = new ArrayList(Session.this.sessionListeners).iterator();
                    while (it.hasNext()) {
                        try {
                            ((SessionListener) it.next()).onUnclaimedAchievement(sessionM, Session.this.unclaimedAchievement);
                        } catch (Throwable th) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(SessionM.TAG, "Exception calling SessionListener.onUnclaimedAchievement()", th);
                            }
                        }
                    }
                    List<Activity> activities = new ArrayList<>(Session.this.startedActivities);
                    for (Activity startedActivity : activities) {
                        if (startedActivity instanceof SessionListener) {
                            try {
                                ((SessionListener) startedActivity).onUnclaimedAchievement(sessionM, Session.this.unclaimedAchievement);
                            } catch (Throwable th2) {
                                if (Log.isLoggable(SessionM.TAG, 6)) {
                                    Log.e(SessionM.TAG, "Exception calling SessionListener.onUnclaimedAchievement()", th2);
                                }
                            }
                        }
                    }
                }
            });
        }
    }

    private synchronized boolean processAvailableAchievement(AchievementImpl achievementImpl) {
        boolean result = false;
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "Process available achievement, activityData: " + achievementImpl);
        }
        ActivityController currentActivityController = getCurrentActivityController();
        if (currentActivityController != null && currentActivityController.getActivity().getActivityType() == SessionM.ActivityType.ACHIEVEMENT) {
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, "Stop available achievement processing because it achievement UI is currently presented");
            }
            return result;
        }
        if (achievementImpl != null && !achievementImpl.isNoDisplay()) {
            setUnclaimedAchievement(achievementImpl);
        } else if (getUnclaimedAchievement() == null) {
            if (Log.isLoggable(TAG, 3)) {
                Log.d(TAG, "No achievement is available");
            }
            return result;
        }
        Activity visibleActivity = getVisibleActivity();
        if ((currentActivityController != null && currentActivityController.isInForeground()) || visibleActivity == null || this.unclaimedAchievement == null || this.unclaimedAchievement.isCustom()) {
            return false;
        }
        SessionM sessionM = SessionM.getInstance();
        boolean present;
        if (visibleActivity instanceof ActivityListener) {
            try {
                present = ((ActivityListener) visibleActivity).shouldAutopresentActivity(sessionM);
            } catch (Throwable th) {
                if (Log.isLoggable(SessionM.TAG, 6)) {
                    Log.e(SessionM.TAG, "Exception calling ActivityListener.shouldAutopresentActivity()", th);
                }
                present = false;
            }
        } else {
            boolean autopresent = isAutopresentMode();
            ActivityListener activityListener = sessionM.getActivityListener();
            present = autopresent;
            if (activityListener != null) {
                try {
                    present = activityListener.shouldAutopresentActivity(sessionM);
                } catch (Throwable th2) {
                    if (Log.isLoggable(SessionM.TAG, 6)) {
                        Log.e(SessionM.TAG, "Exception calling ActivityListener.shouldAutopresentActivity()", th2);
                    }
                }
            }
        }
        if (present) {
            result = true;
            presentActivity(new com.sessionm.api.Activity(SessionM.ActivityType.ACHIEVEMENT), new Object[0]);
        }
        return result;
    }

    public h getRequestQueue() {
        if (this.requestQueue == null && this.contentManager == null) {
            this.requestQueue = new h();
            this.contentManager = new ContentManager();
        }
        return this.requestQueue;
    }

    public boolean isAutopresentMode() {
        return this.autopresentMode;
    }

    public void setAutopresentMode(boolean z) {
        this.autopresentMode = z;
    }

    public Handler getListenerHandler() {
        return this.listenerHandler;
    }

    public void setListenerHandler(Handler handler) {
        if (handler != null) {
            this.listenerHandler = handler;
        }
    }

    public ContentManager getContentManager() {
        return this.contentManager;
    }

    public int getFragmentFrameLayoutId() {
        return this.fragmentFrameLayoutId;
    }

    public void setFragmentFrameLayoutId(int i) {
        this.fragmentFrameLayoutId = i;
    }

    public String getSDKVersion() {
        return Config.getInstance().getValue(Config.SDK_VERSION);
    }

    public boolean isWifiStateEnabled() {
        return this.wifiStateEnabled;
    }

    public void setApplicationContext(Context context) {
        this.appContext = context;
    }

    @Override
    public void onQueueStarted(h hVar) {
    }

    @Override
    public void onQueueStopped(h hVar) {
    }

    @Override
    public void onQueueConnected(h hVar) {
    }

    @Override
    public void onQueueDisconnected(h hVar) {
    }

    @Override
    public void onRequestSent(h hVar, f fVar) {
    }

    @Override
    public void onReplyReceived(h hVar, f fVar) {
        JSONObject jSONObjectS;
        if (fVar.h() == null && fVar.i() && (jSONObjectS = fVar.s()) != null) {
            updateSessionData(jSONObjectS);
        }
    }

    public boolean isExpandedPresentationMode() {
        return this.expandedPresentationMode;
    }

    public void setExpandedPresentationMode(boolean z) {
        if (Log.isLoggable(SessionM.TAG, 4)) {
            Log.i(SessionM.TAG, "Set expanded presentation mode: " + z);
        }
        this.expandedPresentationMode = z;
    }

    private boolean isNetworkAvailable() {
        if (!this.accessNetworkStateEnabled) {
            return true;
        }
        NetworkInfo activeNetworkInfo = ((ConnectivityManager) getApplicationContext().getSystemService(Context.CONNECTIVITY_SERVICE)).getActiveNetworkInfo();
        return activeNetworkInfo != null && activeNetworkInfo.isAvailable();
    }

    private boolean isValidKey(String str) {
        return str.length() == 40 && str.matches("([0-9a-f])*");
    }

    public synchronized boolean notifyCustomAchievementPresented(AchievementActivity achievementActivity) {
        boolean z = false;
        Activity presentingActivity = getPresentingActivity(achievementActivity, new Object[0]);
        if (presentingActivity == null) {
            if (Log.isLoggable(AchievementActivity.TAG, 5)) {
                Log.w(AchievementActivity.TAG, "No started android activities found. Custom achievement will not be claimable.");
            }
        } else {
            if (Log.isLoggable(SessionM.TAG, 4)) {
                Log.i(SessionM.TAG, "Custom achievement presented, Android activity: " + presentingActivity);
            }
            ActivityController activityControllerCreateActivityController = createActivityController(achievementActivity, presentingActivity, new Object[0]);
            notifyUnclaimedAchievementPresented();
            notifyControllerStarted(activityControllerCreateActivityController);
            HashMap map = new HashMap();
            map.put(AchievementImpl.ACHIEVEMENT_ID, "" + ((AchievementImpl) achievementActivity.getAchievement()).getAchievementId());
            getRequestQueue().c(new f(f.d.DELIVERED, map, getApiKey()));
            z = true;
        }
        return z;
    }

    public synchronized void notifyCustomAchievementActivityClaimed(AchievementActivity achievementActivity) {
        if (getCurrentActivityController() != null) {
            getCurrentActivityController().present();
        }
    }

    public void callOnUserUpdatedListener() {
        final UserImpl tmpUser = new UserImpl(this.user);
        this.listenerHandler.post(new Runnable() {
            @Override
            public void run() {
                SessionM sessionM = SessionM.getInstance();
                Iterator it = new ArrayList(Session.this.sessionListeners).iterator();
                while (it.hasNext()) {
                    try {
                        ((SessionListener) it.next()).onUserUpdated(sessionM, tmpUser);
                    } catch (Throwable th) {
                        if (Log.isLoggable(SessionM.TAG, 6)) {
                            Log.e(SessionM.TAG, "Exception calling SessionListener.onUserUpdated()", th);
                        }
                    }
                }
                List<Activity> activities = new ArrayList<>(Session.this.startedActivities);
                for (Activity startedActivity : activities) {
                    if (startedActivity instanceof SessionListener) {
                        try {
                            ((SessionListener) startedActivity).onUserUpdated(sessionM, tmpUser);
                        } catch (Throwable th2) {
                            if (Log.isLoggable(SessionM.TAG, 6)) {
                                Log.e(SessionM.TAG, "Exception calling SessionListener.onUserUpdated()", th2);
                            }
                        }
                    }
                }
            }
        });
    }

    public void setWifiStateEnabled(boolean z) {
        this.wifiStateEnabled = z;
    }

    public a getSessionCache() {
        return ((com.sessionm.a.a.b) getHttpClient()).D();
    }

    public int getAndIncrementRequestCount() {
        int i = this.requestCount;
        this.requestCount++;
        return i;
    }

    public int getRequestCount() {
        return this.requestCount;
    }

    public void resetRequestCount() {
        this.requestCount = 0;
    }

    public boolean collectsLocation() {
        try {
            SharedPreferences sharedPreferences = this.appContext.getSharedPreferences(Config.LOCATION_FILE, 0);
            if (this.resetCollectsLocation) {
                SharedPreferences.Editor editorEdit = sharedPreferences.edit();
                editorEdit.clear();
                editorEdit.commit();
            }
            return sharedPreferences.getBoolean(Config.COLLECT_LOCATION_KEY, true);
        } catch (Exception e) {
            return false;
        }
    }

    public void setCollectionLocation(boolean z) {
        try {
            SharedPreferences.Editor editorEdit = this.appContext.getSharedPreferences(Config.LOCATION_FILE, 0).edit();
            editorEdit.putBoolean(Config.COLLECT_LOCATION_KEY, z);
            editorEdit.commit();
        } catch (Exception e) {
        }
    }

    public void resetCollectsLocation() {
        this.resetCollectsLocation = true;
    }

    public void resetRequestQueue() {
        this.requestQueue = null;
        this.contentManager = null;
        getRequestQueue();
    }

    public void logError(String str, String str2, Throwable th) {
        String string = null;
        if (th != null) {
            StringWriter stringWriter = new StringWriter();
            th.printStackTrace(new PrintWriter(stringWriter));
            string = stringWriter.toString();
        }
        String str3 = String.format(Locale.US, "Application Error: name=%s, message=%s, exception=%s", str, str2, string);
        JSONObject jSONObjectCreate = JSONObject.create();
        jSONObjectCreate.put("error[message]", str3);
        new f(f.d.ERROR, jSONObjectCreate, getApiKey()).send();
    }

    public synchronized void prepareAdvertisement() {
        if (this.preparedController != null) {
            this.preparedController = null;
        }
        com.sessionm.api.Activity activity = new com.sessionm.api.Activity(SessionM.ActivityType.PORTAL);
        final Activity presentingActivity = getPresentingActivity(activity, new Object[0]);
        if (!getSessionState().isStarted()) {
            notifyActivityUnavailable(presentingActivity);
        } else {
            final ActivityController preparingController = new ActivityController(activity, presentingActivity, String.format("%s/%s", Config.getInstance().getValue(Config.ADS_URL), String.format(Locale.US, "apps/%s/ad?force=1&adsonly=1&z=%d", getApiKey(), Long.valueOf(System.currentTimeMillis()))));
            preparingController.loadActivity(new ActivityController.LoadContentListener() {
                @Override
                public void onFailure(Throwable th) {
                    Session.this.notifyActivityUnavailable(presentingActivity);
                }

                @Override
                public void onContentLoaded(String str, String str2) {
                    synchronized (Session.this) {
                        Session.this.preparedController = preparingController;
                        Session.this.listenerHandler.post(new Runnable() {
                            @Override
                            public void run() {
                                SessionM sessionM = SessionM.getInstance();
                                ActivityListener activityListener = sessionM.getActivityListener();
                                if (activityListener != null && (activityListener instanceof com.sessionm.api.ext.ActivityListener)) {
                                    try {
                                        ((com.sessionm.api.ext.ActivityListener) activityListener).onPrepared(sessionM);
                                    } catch (Throwable th) {
                                        if (Log.isLoggable(SessionM.TAG, 6)) {
                                            Log.e(SessionM.TAG, "Exception calling ActivityListener.onPrepared()", th);
                                        }
                                    }
                                }
                                if ((presentingActivity instanceof com.sessionm.api.ext.ActivityListener) && presentingActivity != activityListener) {
                                    try {
                                        ((com.sessionm.api.ext.ActivityListener) presentingActivity).onPrepared(sessionM);
                                    } catch (Throwable th2) {
                                        if (Log.isLoggable(SessionM.TAG, 6)) {
                                            Log.e(SessionM.TAG, "Exception calling ActivityListener.onPrepared()", th2);
                                        }
                                    }
                                }
                            }
                        });
                    }
                }
            });
        }
    }

    public void notifyActivityUnavailable(final Activity presentingActivity) {
        this.listenerHandler.post(new Runnable() {
            @Override
            public void run() {
                SessionM sessionM = SessionM.getInstance();
                ActivityListener activityListener = sessionM.getActivityListener();
                if (activityListener != null) {
                    try {
                        activityListener.onUnavailable(sessionM);
                    } catch (Throwable th) {
                        if (Log.isLoggable(SessionM.TAG, 6)) {
                            Log.e(SessionM.TAG, "Exception calling ActivityListener.onUnavailable()", th);
                        }
                    }
                }
                if (presentingActivity != null && (presentingActivity instanceof ActivityListener) && presentingActivity != activityListener) {
                    try {
                        ((ActivityListener) presentingActivity).onUnavailable(sessionM);
                    } catch (Throwable th2) {
                        if (Log.isLoggable(SessionM.TAG, 6)) {
                            Log.e(SessionM.TAG, "Exception calling ActivityListener.onUnavailable()", th2);
                        }
                    }
                }
            }
        });
    }
}
