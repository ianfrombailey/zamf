package com.glu.blammo;

import android.app.Activity;
import android.app.NotificationManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.res.AssetManager;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.net.Uri;
import android.opengl.GLES20;
import android.os.Bundle;
import android.text.ClipboardManager;
import android.util.Log;
import android.view.KeyEvent;
import android.view.inputmethod.InputMethodManager;
import com.facebook.android.DialogError;
import com.facebook.android.Facebook;
import com.facebook.android.FacebookError;
import com.facebook.android.Util;
import com.glu.plugins.aads.chartboost.ChartboostGlu;
import com.glu.plugins.aads.playhaven.PlayHavenGlu;
import com.glu.plugins.aads.tapjoy.TapjoyGlu;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import com.glu.plugins.ajavatools.AJTBackup;
import com.glu.plugins.ajavatools.AJTDeviceInfo;
import com.glu.plugins.ajavatools.AJTGameInfo;
import com.glu.plugins.ajavatools.AJTInternet;
import com.glu.plugins.ajavatools.AJTUI;
import com.glu.plugins.ajavatools.AJTUtil;
import com.glu.plugins.anotificationsmanager.ANotificationManager;
import com.glu.plugins.asocial.ASocial;
import com.glu.plugins.asocial.AmazonGameCircleGlu;
import com.glu.plugins.astats.FlurryGlu;
import com.glu.plugins.astats.MobileAppTrackerGlu;
import com.tapjoy.TapjoyConnect;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.HashMap;
import java.util.Map;
import java.util.UUID;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

// the gl renderer, and the java object the native game calls back into (store, ads, stats, keyboard, facebook,
// urls). touches queued by the view are handed to the native code at the start of each frame.
public class BlammoRenderer implements GLSurfaceView.Renderer, Facebook.DialogListener {
    public static final int MY_KEYBOARD_ID = -55;
    public static final int kMaxPendingTouchEvents = 64;
    private static AssetManager assetManager;
    public static boolean viewPaused = true;

    public float initialX;
    public float initialY;
    private boolean mHasCalledCreate = false;
    private boolean mHasTextureLost = false;
    private String TAG = "BlammoRenderer";
    public Context mContext;
    public GLSurfaceView mView;
    private NotificationManager mNotificationMgr;
    public String mPackageName;
    public String mAppName;
    public String mAppVersion;
    public String mDeviceId;
    public String mDataDir;
    public String mCacheDir;
    public String mExternalCacheDir;
    public String mExternalFilesDir;
    public String mLocale;
    public int mIcon;
    public boolean mFirstRun = true;
    public BlammoRenderer mRenderer = null;
    public Facebook mFacebook = null;
    public BlammoTouchEvent[] pendingTouchEvents = new BlammoTouchEvent[kMaxPendingTouchEvents];
    public int numPendingTouchEvents = 0;
    private GLSurfaceView.EglHelper mEglhelper = null;
    // phones with a short side under 580 use the keyboard dialog
    private boolean isWVGA = false;
    private KeyboardDialog mKeyboardDialog = null;
    private String mKeyboardText = "Android Beaches";
    private int mKeyboardType = 0;
    private int mKeyboardMaxLen = 0;
    // the native keyboard input manager the text goes to
    private long mKeyboardMgrAddress = 0;
    private boolean keyboardIsShowing = false;

    public enum BlammoTouchEventType {
        kBlammoTouchEvent_Down,
        kBlammoTouchEvent_Up,
        kBlammoTouchEvent_Move,
        kBlammoTouchEvent_Count
    }

    public class BlammoTouchEvent {
        public BlammoTouchEventType type;
        public int index;
        public int numPoints;
        public int tapCount;
        public float[] x;
        public float[] y;
        public int[] id;

        public BlammoTouchEvent() {
        }
    }

    private native void AndroidEvent(int event);

    private native void AppCreate(int width, int height, String appName, String appVersion, String deviceId,
        String dataDir, String cacheDir, String externalCacheDir, String externalFilesDir, boolean landscape,
        String locale);

    private native void AppDestroy();

    private native void AppPause();

    private native void AppRender();

    private native void AppResume(boolean textureLost);

    private native void AppTouchDown(float x, float y, int id, int index);

    private native void AppTouchMove(int numPoints, float[] x, float[] y, int[] id);

    private native void AppTouchUp(float x, float y, int id, int index, int tapCount);

    private native void AppUpdate();

    private native void KeyboardInputMgrChanged(String text, long mgr);

    private native void KeyboardInputMgrDismiss(String text, long mgr);

    private native void facebookCallback(String token);

    private native void facebookRequestCallback(String url, long callback, long userData);

    private native void playbackComplete(int id);

    private native void receivedNotification(int param1, int param2);

    public BlammoRenderer(Context context, GLSurfaceView view, String appName, String appVersion, String deviceId,
        String dataDir, String cacheDir, String externalCacheDir, String externalFilesDir, int icon) {
        this.mContext = context;
        this.mView = view;
        this.mRenderer = this;
        this.mNotificationMgr = (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        this.mPackageName = context.getPackageName();
        this.mAppName = appName;
        this.mAppVersion = appVersion;
        this.mDeviceId = deviceId;
        this.mDataDir = dataDir;
        this.mCacheDir = cacheDir;
        this.mExternalCacheDir = externalCacheDir;
        this.mExternalFilesDir = externalFilesDir;
        this.mLocale = AJTDeviceInfo.GetiOSCompatibleDeviceLanguage();
        this.mIcon = icon;
        assetManager = this.mContext.getAssets();
        for (int a = 0; a < kMaxPendingTouchEvents; a++) {
            this.pendingTouchEvents[a] = new BlammoTouchEvent();
        }
        this.keyboardIsShowing = false;
    }

    // the native game resumes on the gl thread, told whether the textures went with the surface.
    public void onResume() {
        if (this.mHasCalledCreate) {
            this.mView.queueEvent(new Runnable() {
                @Override
                public void run() {
                    AppResume(mHasTextureLost);
                    mHasTextureLost = false;
                }
            });
            viewPaused = false;
        }
        if (this.keyboardIsShowing) {
            showKeyboard(true);
        }
    }

    public void pauseApp() {
    }

    public void onPause() {
        AndroidEvent(100);
        this.mView.queueEvent(new Runnable() {
            @Override
            public void run() {
                AppPause();
            }
        });
        viewPaused = true;
        if (this.keyboardIsShowing) {
            showKeyboard(false);
        }
    }

    @Override
    public void onSurfaceLost() {
        this.mHasTextureLost = true;
    }

    @Override
    public void onSurfaceCreated(GL10 unused, EGLConfig config) {
    }

    @Override
    public void setEglHelper(GLSurfaceView.EglHelper eglhelper) {
        this.mEglhelper = eglhelper;
    }

    public void swapBuffer() {
        if (this.mEglhelper != null) {
            this.mEglhelper.swap();
        }
    }

    @Override
    public void onDrawFrame(GL10 unused) {
        for (int a = 0; a < this.numPendingTouchEvents; a++) {
            switch (this.pendingTouchEvents[a].type) {
                case kBlammoTouchEvent_Down:
                    AppTouchDown(this.pendingTouchEvents[a].x[0], this.pendingTouchEvents[a].y[0],
                        this.pendingTouchEvents[a].id[0], this.pendingTouchEvents[a].index);
                    break;
                case kBlammoTouchEvent_Up:
                    AppTouchUp(this.pendingTouchEvents[a].x[0], this.pendingTouchEvents[a].y[0],
                        this.pendingTouchEvents[a].id[0], this.pendingTouchEvents[a].index,
                        this.pendingTouchEvents[a].tapCount);
                    break;
                case kBlammoTouchEvent_Move:
                    AppTouchMove(this.pendingTouchEvents[a].numPoints, this.pendingTouchEvents[a].x,
                        this.pendingTouchEvents[a].y, this.pendingTouchEvents[a].id);
                    break;
            }
        }
        this.numPendingTouchEvents = 0;
        AppUpdate();
        AppRender();
    }

    // the process ends with the gl thread.
    @Override
    public void onDestroy() {
        if (this.mHasCalledCreate) {
            AppDestroy();
        }
        Log.i("BlammoRenderer", "finished app destroy()");
        System.runFinalizersOnExit(true);
        System.exit(0);
    }

    // the game starts on the first landscape surface.
    @Override
    public void onSurfaceChanged(GL10 unused, int width, int height) {
        if (width >= height) {
            AppCreate(width, height, this.mAppName, this.mAppVersion, this.mDeviceId, this.mDataDir, this.mCacheDir,
                this.mExternalCacheDir, this.mExternalFilesDir, true, this.mLocale);
            this.mHasCalledCreate = true;
            GLES20.glViewport(0, 0, width, height);
            this.isWVGA = Math.min(width, height) < 580;
        }
    }

    private void showKeyboard(boolean visible) {
        this.mView.requestFocus();
        InputMethodManager inputMethodMgr =
            (InputMethodManager) this.mContext.getSystemService(Context.INPUT_METHOD_SERVICE);
        if (visible) {
            inputMethodMgr.hideSoftInputFromWindow(this.mView.getWindowToken(), 0);
            inputMethodMgr.showSoftInput(this.mView, InputMethodManager.SHOW_FORCED);
        } else {
            inputMethodMgr.hideSoftInputFromWindow(this.mView.getWindowToken(), 0);
        }
    }

    // small screens get a dialog with a text field; others the soft keyboard over the view, typed into by onKeyDown.
    public void requestKeyboardInput(final String defaultText, int keyboardType, int maxLen, long mgrAddress,
        final String hintText) {
        if (this.isWVGA) {
            this.mKeyboardMgrAddress = mgrAddress;
            Activity activity = (Activity) this.mContext;
            activity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    mKeyboardDialog = new KeyboardDialog(mContext, mRenderer, defaultText, hintText);
                    mKeyboardDialog.show();
                }
            });
            return;
        }
        this.mKeyboardText = defaultText;
        if (this.mKeyboardText == null) {
            this.mKeyboardText = "";
        }
        this.mKeyboardType = keyboardType;
        this.mKeyboardMaxLen = maxLen;
        this.mKeyboardMgrAddress = mgrAddress;
        showKeyboard(true);
        this.keyboardIsShowing = true;
    }

    public void dismissKeyboard() {
        if (!this.isWVGA) {
            showKeyboard(false);
            if (this.mKeyboardMgrAddress != 0) {
                KeyboardInputMgrDismiss(this.mKeyboardText, this.mKeyboardMgrAddress);
            }
            this.keyboardIsShowing = false;
            this.mView.requestFocus();
        }
    }

    public void dismissKeyboardDialog(String text) {
        if (this.mKeyboardMgrAddress != 0) {
            KeyboardInputMgrChanged(text, this.mKeyboardMgrAddress);
            KeyboardInputMgrDismiss(text, this.mKeyboardMgrAddress);
        }
        Activity activity = (Activity) this.mContext;
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mKeyboardDialog != null) {
                    mKeyboardDialog.dismiss();
                    mKeyboardDialog = null;
                }
            }
        });
        this.mView.requestFocus();
    }

    public String getCurrentAPID() {
        return Blammo.USER_APID == null ? "N/A" : Blammo.USER_APID;
    }

    public String getCurrentVersionName() {
        return AJTGameInfo.GetVersionName();
    }

    public String getCurrentBuildTag() {
        return Blammo.BUILD_TAG;
    }

    public void printCurrentBuildTag() {
        System.err.println("Current Build Tag: " + Blammo.BUILD_TAG);
    }

    public void printCurrentAPID() {
        System.err.println("Current APID: " + Blammo.USER_APID);
    }

    public int getCurrentMarketType() {
        return Blammo.m_marketType;
    }

    // the data pack: the expansion file when OBB_ENABLED, else data.blpk.
    public String getCurrentDownloadFilename() {
        String enable = AJTUtil.GetProperty("OBB_ENABLED");
        boolean obbEnabled = enable != null ? Boolean.parseBoolean(enable) : false;
        if (obbEnabled) {
            return Blammo.BLPK_FILE_NAME;
        }
        return "data.blpk";
    }

    public void StartSpinner() {
        AJTUI.StartIndeterminateProgress(85);
    }

    public void StopSpinner() {
        AJTUI.StopIndeterminateProgress();
    }

    // after a save: a cloud sync (whispersync on amazon, android backup on google) on a level up or once a minute.
    public void SaveComplete(int level, int currencyHard, int currencySoft, int energy) {
        if ((Blammo.m_marketType == Blammo.MARKET_TYPE_AMAZON || Blammo.m_marketType == Blammo.MARKET_TYPE_GOOGLE)
            && Blammo.instance != null) {
            SharedPreferences prefs = Blammo.instance.getSharedPreferences(ASocial.SHAREDPREF_NAME, 0);
            long lastSyncTime = prefs.getLong(AmazonGameCircleGlu.SHAREDPREF_KEY_PREVIOUS_SYNC_TIME, 0);
            int lastSyncLevel = prefs.getInt(AmazonGameCircleGlu.SHAREDPREF_KEY_PREVIOUS_SYNC_LEVEL, 0);
            if (lastSyncLevel < level || System.currentTimeMillis() - lastSyncTime >= 60000) {
                String descriptor = "Level" + (lastSyncLevel < level ? "Up " : " ") + level + " Gold " + currencyHard
                    + " Cash " + currencySoft + " Energy " + energy;
                if (Blammo.m_marketType == Blammo.MARKET_TYPE_AMAZON) {
                    AmazonGameCircleGlu.Sync(descriptor, "");
                } else {
                    AJTBackup.DataChanged();
                }
                SharedPreferences.Editor editor = prefs.edit();
                editor.putLong(AmazonGameCircleGlu.SHAREDPREF_KEY_PREVIOUS_SYNC_TIME, System.currentTimeMillis());
                editor.putInt(AmazonGameCircleGlu.SHAREDPREF_KEY_PREVIOUS_SYNC_LEVEL, level);
                editor.commit();
            }
        }
    }

    public void SetAchievementProgress(String achId, float progress) {
        if (Blammo.m_marketType == Blammo.MARKET_TYPE_AMAZON) {
            AmazonGameCircleGlu.UpdateProgress(achId, progress);
        }
    }

    public void LaunchAchievements() {
        if (Blammo.m_marketType == Blammo.MARKET_TYPE_AMAZON) {
            AmazonGameCircleGlu.ShowAchievementsOverlay();
        }
    }

    public boolean isGCConnected() {
        if (Blammo.m_marketType == Blammo.MARKET_TYPE_AMAZON) {
            return AmazonGameCircleGlu.IsConnected();
        }
        return false;
    }

    public void tapjoySetUserId(String userId) {
        TapjoyGlu.setUserID(userId);
    }

    public void tapjoyShowOffers(String currencyId) {
        if (currencyId != null) {
            if (currencyId.trim().equals("gold")) {
                TapjoyGlu.launch(AJTUtil.GetProperty("TJ_CURRENCY_ID_1"));
            } else if (currencyId.trim().equals("cash")) {
                TapjoyGlu.launch(AJTUtil.GetProperty("TJ_CURRENCY_ID_2"));
            } else {
                Log.d(this.TAG, "Invalid show offers ID: " + currencyId);
            }
            return;
        }
        Log.d(this.TAG, "TJ Calling show offers on null currecyID");
    }

    public void tapjoyActionComplete(String action) {
        TapjoyGlu.actionComplete(action);
    }

    public void tapjoyShowBannerAd(boolean show) {
        Log.d(this.TAG, "No banner ads should be shown..... tapjoyShowBannerAd : " + show);
    }

    public void tapjoyTriggerFeaturedInstall() {
        Blammo.interruptsOccurred = Blammo.TJ_FEATURED_ADS_INTERVAL;
    }

    public void tapjoyTriggerTutorialComplete() {
        if (Blammo.m_marketType == Blammo.MARKET_TYPE_GOOGLE) {
            TapjoyConnect.getTapjoyConnectInstance().actionComplete("8fe30bc6-c11b-4e4a-a044-a52289ee75d8");
        } else {
            Log.d(this.TAG, "Tutorial Complete ID not used for martkets other that Google");
        }
    }

    public void showFeaturedInstallAd() {
        Log.d(this.TAG, "No featured ads should be used in titles going forward");
    }

    public void sessionMLogAction(String id) {
        if (Blammo.sessionM != null) {
            Blammo.sessionM.logAction(id);
        }
    }

    // the portal button only while a sessionm session is started (1) or starting (2); 53 is top right.
    public void showSessionMButton(boolean show) {
        if (show) {
            if (Blammo.sessionMPortalButton == null || Blammo.sessionM == null) {
                return;
            }
            if (Blammo.sessionM.getSessionStatus() == 1 || Blammo.sessionM.getSessionStatus() == 2) {
                Blammo.sessionMPortalButton.showPortalButton(53);
            }
            return;
        }
        if (Blammo.sessionMPortalButton != null) {
            Blammo.sessionMPortalButton.hidePortalButton();
        }
    }

    // slot 0 is the gold zone, 1 the cash zone.
    public boolean isAdColonyVideoAvailable(int slot) {
        if (Blammo.videoAdsManager != null) {
            if (slot == 0) {
                return Blammo.videoAdsManager.isVideoAdAvailable("gold");
            }
            if (slot == 1) {
                return Blammo.videoAdsManager.isVideoAdAvailable("cash");
            }
        }
        return false;
    }

    public void preapreVideos() {
        if (Blammo.videoAdsManager != null) {
            Blammo.videoAdsManager.prepareNextVideo("gold");
            Blammo.videoAdsManager.prepareNextVideo("cash");
        }
    }

    public void launchVideo(int slot, String customID) {
        if (Blammo.videoAdsManager != null) {
            Blammo.videoAdsManager.setCustomID(customID);
            if (slot == 0) {
                Blammo.videoAdsManager.launch("gold");
            } else if (slot == 1) {
                Blammo.videoAdsManager.launch("cash");
            }
        }
    }

    public void clearAllNotifications() {
        ANotificationManager.ClearScheduledNotifications();
    }

    // date is in seconds since the epoch.
    public void scheduleNotification(long date, String bodyText, String actionText, String soundFile, int param1,
        int param2) {
        long modDate = date * 1000;
        ANotificationManager.ScheduleNotificationMillisFromEpoch(modDate, bodyText, null);
    }

    public void toggleNotifications(boolean active) {
        if (active != ANotificationManager.IsEnabled()) {
            FlurryGlu.LogEvent("NOTIFICATIONS_TOGGLED", new String[] {"value", String.valueOf(active)});
        }
        ANotificationManager.SetEnabled(active);
    }

    public void notificationPrompt() {
        if (AJTUtil.GetRunCount() < 2) {
            AJTUI.ShowNotificationPrompt("onNotificationClicked");
        }
    }

    public int notificationsAreEnabled() {
        return ANotificationManager.IsEnabled() ? 1 : 0;
    }

    @SuppressWarnings("unchecked")
    public void logFlurryEvent(String eventName, HashMap eventParams) {
        FlurryGlu.LogEvent(eventName, (Map<String, String>) eventParams, false);
    }

    public void ph_openRequest() {
    }

    // more_games goes through playhaven's blocking call; chartboost gets every placement too.
    public void ph_contentRequest(String trigger) {
        if (trigger != null && trigger.contains("more_games")) {
            PlayHavenGlu.showSync(trigger);
        } else {
            PlayHavenGlu.show(trigger);
        }
        ChartboostGlu.show(trigger);
    }

    public void mat_logCustomEvent(String eventName) {
        MobileAppTrackerGlu.trackAction(eventName);
    }

    public void cb_logCustomEvent(String eventName) {
        ChartboostGlu.sendEvent(eventName);
    }

    public boolean canMakePurchases() {
        return Blammo.iapInterface.isBillingSupported();
    }

    public boolean makePurchase(String id, int iap) {
        Blammo.iapInterface.currentSku = id.toLowerCase();
        AInAppPurchase.requestPurchase(Blammo.iapInterface.currentSku);
        return true;
    }

    public void iapTick() {
        Blammo.iapTick();
    }

    public void restorePurchases() {
        Blammo.restorePurchases();
    }

    public void queryStoreItems(String[] skus) {
        Blammo.iapInterface.queryStoreItems(skus);
    }

    public String queryStorePrice(String sku) {
        return Blammo.iapInterface.getPrice(sku);
    }

    public AssetManager OS_GetAssetManager() {
        if (assetManager == null) {
            Log.e("BLAMMO", "assetManger is null!!!! Bad times!!!!");
        }
        return assetManager;
    }

    // seconds <= 0 is now as a time of day; otherwise "MMM d at hh:mm a" (fancy), "MMM d y" (mmmddy) or time and
    // date.
    public String formatCurrentTime(double seconds, boolean fancy, boolean mmmddy) {
        try {
            if (seconds <= 0.0) {
                Date date = new Date();
                SimpleDateFormat df = new SimpleDateFormat("hh:mm a");
                return df.format(date);
            } else if (fancy) {
                Date date = new Date(((long) seconds) * 1000);
                SimpleDateFormat df = new SimpleDateFormat("MMM d");
                SimpleDateFormat tf = new SimpleDateFormat("hh:mm a");
                String time = df.format(date) + " at " + tf.format(date);
                return time;
            } else if (mmmddy) {
                Date date = new Date(((long) seconds) * 1000);
                SimpleDateFormat df = new SimpleDateFormat("MMM d y");
                String time = df.format(date);
                return time;
            } else {
                Date date = new Date(((long) seconds) * 1000);
                SimpleDateFormat df = new SimpleDateFormat("hh:mm a - MM/dd/yy");
                return df.format(date);
            }
        } catch (Exception e) {
            return "";
        }
    }

    public void quitGame() {
        Log.d(this.TAG, "quitGame()");
        ((Activity) this.mContext).finish();
    }

    // "more_games" is the glu more games page; on amazon the google play links go to the amazon store.
    public void openUrl(String url) {
        String newURL = url.trim();
        if (newURL.equals("more_games")) {
            newURL = AJTInternet.getMoreGamesURL();
        }
        if (!newURL.startsWith("http://") && !newURL.startsWith("https://") && !newURL.startsWith("market://")
            && !newURL.startsWith("amzn://")) {
            newURL = "http://" + url;
        }
        if (Blammo.m_marketType == Blammo.MARKET_TYPE_AMAZON) {
            if (newURL.equals("market://details?id=com.glu.zamf1")) {
                newURL = "http://www.amazon.com/gp/mas/dl/android?p=com.glu.zamf1";
            } else if (newURL.equals("http://gcs.glu.com/gcs/android/index.jsp?src=zamf1")) {
                newURL = "http://gcs.glu.com/gcs/fe?wsid=2&cid=157873&src=zamf_app";
            } else if (newURL.equals("http://play.google.com/store/apps/details?id=com.glu.zamf1")) {
                newURL = "http://www.amazon.com/gp/mas/dl/android?p=com.glu.zamf1";
            }
        }
        Intent browser = new Intent(Intent.ACTION_VIEW, Uri.parse(newURL));
        this.mContext.startActivity(browser);
    }

    public void launchRtG() {
        Intent browser = new Intent(Intent.ACTION_VIEW, Uri.parse(AJTInternet.getGameURL()));
        this.mContext.startActivity(browser);
    }

    public String genUUID() {
        return UUID.randomUUID().toString();
    }

    public void copyStringToClipboard(final String text) {
        final Activity activity = (Activity) this.mContext;
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                ClipboardManager ClipMan = (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
                ClipMan.setText(text);
            }
        });
    }

    // a facebook app request dialog; the result goes back to the native callback as a query string.
    public void facebookRequest(String message, String title, String extraData, String filter, final long callback,
        final long userData) {
        if (this.mFacebook != null) {
            final Bundle params = new Bundle();
            if (message != null) {
                params.putString("message", message);
            }
            if (title != null) {
                params.putString("title", title);
            }
            if (extraData != null) {
                params.putString("data", extraData);
            }
            if (filter != null) {
                params.putString("filters", filter);
            }
            Activity activity = (Activity) this.mContext;
            activity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    mFacebook.dialog(mContext, "apprequests", params, new Facebook.DialogListener() {
                        @Override
                        public void onComplete(Bundle values) {
                            Log.d(TAG, "facebook ~~onComplete");
                            if (callback != 0) {
                                String request = values.getString("request");
                                if (request != null) {
                                    values.remove("request");
                                }
                                String url = "request=" + request + "&" + Util.encodeUrl(values);
                                facebookRequestCallback(url, callback, userData);
                            }
                        }

                        @Override
                        public void onFacebookError(FacebookError e) {
                            Log.i(TAG, "facebook ~~onFacebookError");
                        }

                        @Override
                        public void onError(DialogError e) {
                            Log.i(TAG, "facebook ~~onError");
                        }

                        @Override
                        public void onCancel() {
                            Log.d(TAG, "facebook ~~onCancel");
                        }
                    });
                }
            });
        }
    }

    public void facebookCreate(String appId) {
        if (this.mFacebook == null) {
            this.mFacebook = new Facebook(appId);
        }
    }

    public void facebookLogin() {
        try {
            if (this.mFacebook != null) {
                facebookLogout();
                final Activity activity = (Activity) this.mContext;
                activity.runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        mFacebook.authorize(activity, new String[] {"offline_access", "publish_stream"}, mRenderer);
                    }
                });
            }
        } catch (Exception e) {
            Log.i(this.TAG, "facebook login Exception");
        }
    }

    public void facebookLogout() {
        try {
            if (this.mFacebook != null) {
                this.mFacebook.logout(this.mContext);
            }
        } catch (Exception e) {
            Log.i(this.TAG, "facebook logout Exception");
        }
    }

    // login result: the access token goes to the native code.
    @Override
    public void onComplete(Bundle values) {
        facebookCallback(values.getString(Facebook.TOKEN));
    }

    @Override
    public void onFacebookError(FacebookError e) {
        Log.i(this.TAG, "facebook ~~onFacebookError");
    }

    @Override
    public void onError(DialogError e) {
        Log.i(this.TAG, "facebook ~~onError");
    }

    @Override
    public void onCancel() {
    }

    // back is eaten while the keyboard is up.
    public boolean onKeyPreIme(int keyCode, KeyEvent event) {
        Log.d("KEYBOARD", "onKeyPreIme - keyCode: " + keyCode + " event: " + event.getAction());
        return this.keyboardIsShowing && keyCode == KeyEvent.KEYCODE_BACK;
    }

    // soft keyboard typing into mKeyboardText; volume keys go to the system, every other key down to the game too.
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        Log.d("KEYBOARD", "Catching onKeyCode keyCode: " + keyCode + " event: " + event.getAction());
        if (keyCode == KeyEvent.KEYCODE_VOLUME_UP || keyCode == KeyEvent.KEYCODE_VOLUME_DOWN) {
            return false;
        }
        if (event.getAction() != KeyEvent.ACTION_DOWN) {
            return true;
        }
        if (keyCode == KeyEvent.KEYCODE_ENTER || keyCode == KeyEvent.KEYCODE_BUTTON_SELECT) {
            dismissKeyboard();
            return true;
        }
        if (keyCode == KeyEvent.KEYCODE_DEL) {
            if (this.mKeyboardText.length() <= 1) {
                this.mKeyboardText = "";
            } else {
                this.mKeyboardText = this.mKeyboardText.substring(0, this.mKeyboardText.length() - 1);
            }
            if (this.mKeyboardMgrAddress != 0) {
                KeyboardInputMgrChanged(this.mKeyboardText, this.mKeyboardMgrAddress);
            }
            return true;
        }
        if (this.mKeyboardText.length() < this.mKeyboardMaxLen) {
            char c = (char) event.getUnicodeChar(event.getMetaState());
            if (event.getCharacters() != null) {
                this.mKeyboardText += event.getCharacters();
                if (this.mKeyboardMgrAddress != 0) {
                    KeyboardInputMgrChanged(this.mKeyboardText, this.mKeyboardMgrAddress);
                }
            } else if (c != 0) {
                this.mKeyboardText += c;
                if (this.mKeyboardMgrAddress != 0) {
                    KeyboardInputMgrChanged(this.mKeyboardText, this.mKeyboardMgrAddress);
                }
            }
        }
        AndroidEvent(keyCode);
        return true;
    }

    public boolean OS_IsNetworkConnected() {
        try {
            ConnectivityManager cm = (ConnectivityManager) this.mContext.getSystemService(Context.CONNECTIVITY_SERVICE);
            NetworkInfo info = cm.getActiveNetworkInfo();
            return info != null && info.isConnected();
        } catch (Exception e) {
            return false;
        }
    }

    public void ShowOSPopup(String title, String message, String button) {
        AJTUI.ShowAlert("", title, message, button, "", "");
    }

    public String GetDeviceCountry() {
        return AJTDeviceInfo.GetDeviceCountry();
    }
}
