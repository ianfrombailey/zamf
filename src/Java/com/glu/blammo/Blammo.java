package com.glu.blammo;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.media.AudioManager;
import android.os.Bundle;
import android.os.Environment;
import android.os.PowerManager;
import android.util.Base64;
import android.util.Log;
import android.view.WindowManager;
import android.widget.ViewFlipper;
import com.glu.plugins.aads.AAds;
import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.glu.plugins.aads.chartboost.ChartboostGlu;
import com.glu.plugins.aads.playhaven.PlayHavenCallbacks;
import com.glu.plugins.aads.playhaven.PlayHavenGlu;
import com.glu.plugins.aads.sessionm.PortalButtonGlu;
import com.glu.plugins.aads.sessionm.SessionMCallbacks;
import com.glu.plugins.aads.sessionm.SessionMGluImpl;
import com.glu.plugins.aads.tapjoy.TapjoyCallbacks;
import com.glu.plugins.aads.tapjoy.TapjoyGlu;
import com.glu.plugins.aads.video.AdColonyVideoManager;
import com.glu.plugins.aads.video.VideoAdsCallbacks;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import com.glu.plugins.ainapppurchase.IAPType;
import com.glu.plugins.ajavatools.AJTGameInfo;
import com.glu.plugins.ajavatools.AJTUtil;
import com.glu.plugins.ajavatools.AJavaTools;
import com.glu.plugins.ajavatools.AJavaToolsCallbacks;
import com.glu.plugins.ajavatools.AJavaToolsPlatformEnvironment;
import com.glu.plugins.anotificationsmanager.ANotificationManager;
import com.glu.plugins.anotificationsmanager.ANotificationsManagerPlatformEnvironment;
import com.glu.plugins.asocial.ASocial;
import com.glu.plugins.asocial.AmazonGameCircleGlu;
import com.glu.plugins.asocial.PlayGameServicesGlu;
import com.glu.plugins.astats.AStats;
import com.glu.plugins.astats.AStatsPlatformEnviornment;
import com.glu.plugins.astats.FlurryGlu;
import com.glu.plugins.astats.MobileAppTrackerGlu;
import com.glu.plugins.logging.LoggingUtils;
import com.glu.zamf1.R;
import com.google.android.vending.expansion.downloader.impl.DownloaderService;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FilenameFilter;
import java.io.InputStreamReader;
import java.sql.Timestamp;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import javax.crypto.Cipher;
import javax.crypto.spec.SecretKeySpec;

// the game's activity: loads libzamf1.so, sets up every glu plugin (java tools, notifications, play games, in-app
// purchase, stats, ads), and shows the gl view the native game draws into.
public class Blammo extends Activity {
    public static String BLPK_FILE_NAME;
    public static String BLPK_SAVE_FOLDER;
    public static String BLPK_SDCARD;
    private static final String EXP_PATH = "/Android/obb/";
    public static final int MARKET_TYPE_GOOGLE = 0;
    public static final int MARKET_TYPE_AMAZON = 1;
    public static final int MARKET_TYPE_TSTORE = 2;
    public static final int PURCHASING_STATE_NONE = 0;
    public static final int PURCHASING_STATE_PURCHASE_SUCCEEDED = 1;
    public static final int PURCHASING_STATE_PURCHASE_FAILED = 2;
    public static final int PURCHASING_STATE_PURCHASE_USER_CANCELLED = 3;
    public static final int PURCHASING_STATE_NOT_IN_REGION = 4;
    public static String TJ_APP_ID;
    private static final String TJ_FA_RECORD = "FA";
    public static final int TJ_FEATURED_ADS_INTERVAL = 8;
    private static final String TJ_PREFS = "Tapjoy";
    public static AJavaToolsCallbacks ajtcallbacks;
    public static BlammoIAPEnvironment iapInterface;
    public static int interruptsOccurred;
    public static Context mContext;
    public static int m_purchasingState;
    public boolean downloadComplete;
    private ViewFlipper mFlipper;
    private GLSurfaceView mGLView;
    private PowerManager.WakeLock m_wakeLock = null;
    private PowerManager pm;
    private PowerManager.WakeLock wakeLock;

    public static int mIcon = 0;
    private static String mPayloadContents = null;
    public static Activity instance = null;
    private static String TAG = "Blammo";
    public static boolean m_appPaused = true;
    public static boolean gameIsShowing = false;
    public static int m_marketType = -1;
    public static AAdsPlatformEnvironment aadsPlatformEnviornment = new AAdsPlatformEnvironment() {
        @Override
        public Activity getCurrentActivity() {
            return Blammo.instance;
        }
    };
    static PlayHavenCallbacks pcb = new PlayhavenCallbacksBlammo();
    static TapjoyCallbacks tcb = new TapjoyCallbacksBlammo();
    public static AdColonyVideoManager videoAdsManager = null;
    public static SessionMGluImpl sessionM = null;
    public static PortalButtonGlu sessionMPortalButton = null;
    private static SessionMCallbacks sessionMCallbacks = null;
    public static String USER_APID = null;
    public static String BUILD_TAG = null;
    private static Cipher myCipher = null;
    private static SecretKeySpec skeySpec = null;
    public static boolean goingToDie = false;

    public static native boolean awardAsyncPurchase(String product);

    public static native void dismissPleaseWait();

    public static native void notifyAsyncAwarded(boolean awarded);

    public static native boolean onPurchaseResponse(boolean succeeded, String product);

    public static native void onQueryStoreItemsResponse(String[] products);

    public static native void refreshIAP();

    // aes with a fixed key, for encrypt / decrypt.
    static {
        try {
            myCipher = Cipher.getInstance("AES");
            skeySpec = new SecretKeySpec("ILoveGluGames!!!".getBytes(), "AES");
        } catch (Exception e) {
            Log.i("Blammo", "No encryption can be instantiated. Using plaintext!");
        }
    }

    public static final Object ITEM_MANAGEMENT_LOCK = new Object();

    @SuppressLint("NewApi")
    public static String encrypt(String cleartext) throws Exception {
        Log.i(TAG, "Encrypting " + cleartext);
        myCipher.init(Cipher.ENCRYPT_MODE, skeySpec);
        return Base64.encodeToString(myCipher.doFinal(cleartext.getBytes("UTF-8")), Base64.NO_PADDING);
    }

    @SuppressLint("NewApi")
    public static String decrypt(String ciphertext) throws Exception {
        myCipher.init(Cipher.DECRYPT_MODE, skeySpec);
        return new String(myCipher.doFinal(Base64.decode(ciphertext, Base64.NO_PADDING)));
    }

    // <sd card>/Android/obb/<package>/main.<version>.<package>.obb, or "" without an sd card or version.
    static String getObbName(Context ctx, int mainVersion) {
        String packageName = ctx.getPackageName();
        if (!Environment.getExternalStorageState().equals(Environment.MEDIA_MOUNTED)) {
            return "";
        }
        File root = Environment.getExternalStorageDirectory();
        File expPath = new File(root.toString() + EXP_PATH + packageName);
        if (mainVersion <= 0) {
            return "";
        }
        String ret = expPath + File.separator + "main." + mainVersion + "." + packageName + ".obb";
        return ret;
    }

    public void setDownloadComplete(boolean complete) {
        this.downloadComplete = complete;
    }

    // the one main*.obb in the expansion folder; with more than one the folder is deleted (if empty) and null
    // returned.
    static String getMainExpansionFiles(Context ctx) {
        String packageName = ctx.getPackageName();
        if (Environment.getExternalStorageState().equals(Environment.MEDIA_MOUNTED)) {
            File root = Environment.getExternalStorageDirectory();
            File expPath = new File(root.toString() + EXP_PATH + packageName);
            File[] list = expPath.listFiles(new FilenameFilter() {
                @Override
                public boolean accept(File d, String name) {
                    return name.startsWith("main") && name.endsWith(".obb");
                }
            });
            if (list.length == 1) {
                return list[0].getName();
            }
            if (list.length > 1) {
                expPath.delete();
            }
        }
        return null;
    }

    @Override
    public void onCreate(Bundle savedInstanceState) {
        Log.d(TAG, "Blammo.onCreate()");
        super.onCreate(savedInstanceState);
        instance = this;
        goingToDie = false;
        m_appPaused = false;
        gameIsShowing = false;
        // a .gludebug file on the sd card turns the plugin logs on
        LoggingUtils.initLoggers(new File(Environment.getExternalStorageDirectory().toString() + "/.gludebug").exists());
        System.loadLibrary("zamf1");
        System.loadLibrary("crypto");
        System.loadLibrary("ssl");
        mIcon = R.drawable.app_icon;
        instance.setVolumeControlStream(AudioManager.STREAM_MUSIC);
        setBuildTag();

        AJavaToolsPlatformEnvironment ajtpe = new AJavaToolsPlatformEnvironment() {
            @Override
            public Activity getCurrentActivity() {
                return Blammo.instance;
            }
        };
        ajtcallbacks = new BlammoAJavaToolsCallbacks();
        AJavaTools.Init(ajtpe, ajtcallbacks, false);
        String temp = AJTUtil.GetProperty("Glu-Market-Type");
        ANotificationsManagerPlatformEnvironment anmpe = new ANotificationsManagerPlatformEnvironment() {
            @Override
            public Activity getCurrentActivity() {
                return Blammo.instance;
            }
        };
        ANotificationManager.Init(anmpe, false, temp, null, null, null, null);
        if (temp != null && temp.equals("amazon")) {
            m_marketType = MARKET_TYPE_AMAZON;
        } else if (temp != null && temp.equals("tstore")) {
            m_marketType = MARKET_TYPE_TSTORE;
        } else {
            m_marketType = MARKET_TYPE_GOOGLE;
        }

        ASocial.Init(false);
        ASocialBlammoEnvironment environment = new ASocialBlammoEnvironment();
        PlayGameServicesGlu.Init(environment, environment, 3, false);
        iapInterface = new BlammoIAPEnvironment(instance);
        AInAppPurchase.init(iapInterface, AJTUtil.GetProperty("Glu-Market-Type", "google"), false,
            AJTUtil.GetProperty("APP_PUBLIC_KEY"), null);
        if (m_marketType == MARKET_TYPE_AMAZON) {
            AmazonGameCircleGlu.Init(null, 3);
        }
        AStatsPlatformEnviornment aspe = new AStatsPlatformEnviornment() {
            @Override
            public Activity getCurrentActivity() {
                return Blammo.instance;
            }
        };
        AStats.Init(aspe, false);
        MobileAppTrackerGlu.init(AJTUtil.GetProperty("MAT_PACKAGE"), AJTUtil.GetProperty("MAT_KEY"));

        // the data pack is the expansion file
        BLPK_SAVE_FOLDER = Environment.getExternalStorageDirectory().getAbsolutePath() + EXP_PATH
            + AJTGameInfo.GetPackageName() + "/";
        BLPK_FILE_NAME = AJTUtil.GetProperty(DownloaderService.KEY_OBB_MAIN_FN);
        BLPK_SDCARD = BLPK_SAVE_FOLDER + BLPK_FILE_NAME;
        String plan = AJTUtil.GetOBBDownloadPlan();
        if (!plan.equals("old")) {
            if (AJTUtil.GetRunCount() <= 1) {
                Log.d(TAG, "OBB Flurry: ANDROID_OBB_FIRST_TIME_INSTALL_SUCCEEDED: " + plan);
                FlurryGlu.LogEvent("ANDROID_OBB_FIRST_TIME_INSTALL_SUCCEEDED",
                    new String[] {String.valueOf(AJTGameInfo.GetVersionCode()), plan});
            } else {
                Log.d(TAG, "OBB Flurry: ANDROID_OBB_UPGRADE_SUCCEEDED: " + plan);
                FlurryGlu.LogEvent("ANDROID_OBB_UPGRADE_SUCCEEDED",
                    new String[] {String.valueOf(AJTGameInfo.GetVersionCode()), plan});
            }
        }
        if (AJTUtil.IsDataRestored()) {
            Log.d(TAG, "OBB Flurry: ANDROID_DATA_RESTORED");
            FlurryGlu.LogEvent("ANDROID_DATA_RESTORED", new String[] {"value", "true"});
        }

        AAds.Init(false, aadsPlatformEnviornment);
        PlayHavenGlu.init(aadsPlatformEnviornment, pcb, AJTUtil.GetProperty("PH_APP_TOKEN"),
            AJTUtil.GetProperty("PH_APP_SECRET"));
        ChartboostGlu.init(aadsPlatformEnviornment, AJTUtil.GetProperty("CHARTBOOST_APP_ID"),
            AJTUtil.GetProperty("CHARTBOOST_APP_SIG"));
        TapjoyGlu.init(aadsPlatformEnviornment, tcb, AJTUtil.GetProperty("TJ_CURRENCY_ID_1"),
            AJTUtil.GetProperty("TJ_SECRET_ID_1"), "640x100");
        // adcolony videos for gold and cash
        String temp2 = AJTUtil.GetProperty("ADCOLONY_APP_ID");
        if (temp2 != null && temp2.length() > 5) {
            List<String> zones = new ArrayList<String>(2);
            zones.add(AJTUtil.GetProperty("ADCOLONY_ZONEGOLD_ID"));
            zones.add(AJTUtil.GetProperty("ADCOLONY_ZONECASH_ID"));
            List<String> rewardTypes = new ArrayList<String>(2);
            rewardTypes.add("gold");
            rewardTypes.add("cash");
            VideoAdsCallbacks callbacks = new BlammoVideoAdsCallbacks();
            videoAdsManager = new AdColonyVideoManager(aadsPlatformEnviornment, callbacks, temp2,
                AJTGameInfo.GetVersionName(), zones, rewardTypes);
            videoAdsManager.init();
        }
        SharedPreferences settings = getSharedPreferences(TJ_PREFS, MODE_PRIVATE);
        interruptsOccurred = settings.getInt(TJ_FA_RECORD, 0);
        String temp3 = AJTUtil.GetProperty("SESSIONM_APP_ID");
        if (temp3 != null && temp3.length() > 5) {
            sessionMCallbacks = new BlammoSessionMCallbacks();
            int portalButtonId =
                instance.getResources().getIdentifier("sessionm_icon", "drawable", AJTGameInfo.GetPackageName());
            sessionM = new SessionMGluImpl(temp3, aadsPlatformEnviornment, sessionMCallbacks);
            sessionMPortalButton = new PortalButtonGlu(aadsPlatformEnviornment, portalButtonId, 0);
            sessionM.setAutoPresentModeEnabled(true);
        }

        this.mGLView = new BlammoOpenGLES20SurfaceView(this, mIcon);
        this.mGLView.setId(424242);
        setContentView(this.mGLView);
        mContext = this;
        try {
            new Thread() {
                @Override
                public void run() {
                    AJTUtil.VerifySignature();
                }
            }.start();
        } catch (Exception e) {
        }
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        AInAppPurchase.onActivityResult(requestCode, resultCode, data);
        ASocial.onActivityResult(requestCode, resultCode, data);
    }

    public void releaseWakeLock() {
        if (this.m_wakeLock != null) {
            this.m_wakeLock.release();
            this.m_wakeLock = null;
        }
    }

    public void acquireWakeLock() {
        if (this.m_wakeLock == null) {
            PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
            this.m_wakeLock = pm.newWakeLock(PowerManager.SCREEN_BRIGHT_WAKE_LOCK, "GluGame");
            this.m_wakeLock.acquire();
        }
    }

    @Override
    protected void onStart() {
        super.onStart();
        if (m_marketType == MARKET_TYPE_GOOGLE) {
            ChartboostGlu.startSession();
        }
        if (sessionM != null && instance != null) {
            sessionM.onStart(instance);
        }
    }

    // the gl view pauses with the window focus.
    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            this.mGLView.onResume();
        } else {
            this.mGLView.onPause();
        }
    }

    @Override
    protected void onPause() {
        interruptsOccurred++;
        m_appPaused = true;
        if (this.wakeLock != null) {
            this.wakeLock.release();
        }
        Log.i("BLAMMO", "GLView onPause OK");
        if (m_marketType == MARKET_TYPE_AMAZON) {
            Date date = new Date();
            AmazonGameCircleGlu.Sync("SessionEnd-" + new Timestamp(date.getTime()),
                AmazonGameCircleGlu.CONFLICT_STRATEGY_AUTO_TO_IGNORE);
        }
        if (sessionM != null && instance != null) {
            sessionM.onPause(instance);
        }
        if (videoAdsManager != null && instance != null) {
            videoAdsManager.onPause(instance);
        }
        if (instance != null) {
            PlayHavenGlu.onPause(instance);
        }
        super.onPause();
    }

    // back goes to chartboost and sessionm only; the activity does not finish.
    @Override
    public void onBackPressed() {
        ChartboostGlu.onBackPressed();
        if (sessionM != null) {
            sessionM.onBackPressed();
        }
    }

    @Override
    protected void onResume() {
        if (this.wakeLock != null) {
            this.wakeLock.acquire();
        }
        m_appPaused = false;
        MobileAppTrackerGlu.onResume();
        ASocial.onResume();
        if (sessionM != null && instance != null) {
            sessionM.onResume(instance);
        }
        if (videoAdsManager != null && instance != null) {
            videoAdsManager.onResume(instance);
        }
        if (instance != null) {
            PlayHavenGlu.onResume(instance);
        }
        super.onResume();
    }

    @Override
    protected void onDestroy() {
        USER_APID = null;
        BUILD_TAG = null;
        ChartboostGlu.onDestroy();
        if (sessionM != null) {
            sessionM.destroy();
        }
        if (videoAdsManager != null) {
            videoAdsManager.destroy();
        }
        instance = null;
        super.onDestroy();
    }

    @Override
    protected void onStop() {
        SharedPreferences settings = getSharedPreferences(TJ_PREFS, MODE_PRIVATE);
        SharedPreferences.Editor editor = settings.edit();
        editor.putInt(TJ_FA_RECORD, interruptsOccurred);
        editor.commit();
        ASocial.onStop();
        if (sessionM != null && instance != null) {
            sessionM.onStop(instance);
        }
        super.onStop();
    }

    // the store sku is the lower case product name. always true.
    public boolean makePurchase(String id, int iap) {
        iapInterface.currentSku = id.toLowerCase();
        AInAppPurchase.requestPurchase(iapInterface.currentSku, IAPType.INAPPPURCHASE.toInt(), null);
        return true;
    }

    public static void restorePurchases() {
        AInAppPurchase.queryOwnedItems();
    }

    public static void iapTick() {
    }

    public static DataInputStream getDataInputStream(String filename) {
        try {
            return new DataInputStream(instance.openFileInput(filename));
        } catch (FileNotFoundException e) {
            Log.d("Blammo", "cannot open DataInputStream from file: " + filename + " - File not found.");
            return null;
        }
    }

    public static DataOutputStream getDataOutputStream(String filename, boolean append) {
        try {
            return new DataOutputStream(instance.openFileOutput(filename, append ? MODE_APPEND : MODE_PRIVATE));
        } catch (Exception e) {
            Log.d("Blammo", "cannot open DataOutputStream - " + e.getMessage());
            return null;
        }
    }

    // the first line of res/raw/build; "LOCAL" without it, "ERROR" when it can't be read.
    private static void setBuildTag() {
        BUILD_TAG = "LOCAL";
        InputStreamReader fr = null;
        try {
            fr = new InputStreamReader(instance.getResources().openRawResource(R.raw.build));
            String line = readLine(fr);
            if (line != null) {
                BUILD_TAG = line;
            }
        } catch (Exception e) {
            Log.i("Stardom", "Failed to get build tag from file.");
            BUILD_TAG = "ERROR";
        } finally {
            if (fr != null) {
                try {
                    fr.close();
                } catch (Exception e) {
                }
            }
        }
    }

    // one line, trimmed; null at the end of the stream.
    public static String readLine(InputStreamReader fr) throws Exception {
        StringBuffer sb = new StringBuffer("");
        while (true) {
            int ic = fr.read();
            if (ic != -1) {
                char c = (char) ic;
                if (c == '\n') {
                    return sb.toString().trim();
                }
                sb.append(c);
            } else {
                if (sb.toString().equals("")) {
                    return null;
                }
                return sb.toString().trim();
            }
        }
    }

    // true when a known root, cheat or backup tool is installed.
    public static boolean isRooted() {
        try {
            List<PackageInfo> pl = instance.getPackageManager().getInstalledPackages(PackageManager.GET_ACTIVITIES);
            for (PackageInfo p : pl) {
                if (p.packageName.equals("com.noshufou.android.su") || p.packageName.equals("com.noshufou.android.su.elite")
                    || p.packageName.equals("com.cih.game_cih") || p.packageName.equals("com.cih.gamecih")
                    || p.packageName.equals("com.keramidas.TitaniumBackup")
                    || p.packageName.equals("com.keramidas.TitaniumBackupPro")
                    || p.packageName.equals("com.speedsoftware.rootexplorer")
                    || p.packageName.equals("com.koushikdutta.rommanager")
                    || p.packageName.equals("com.koushikdutta.rommanager.license")) {
                    return true;
                }
            }
        } catch (Exception e) {
        }
        return false;
    }

    public void hideTapjoyBannerView() {
        TapjoyGlu.hide();
    }

    public void showTapjoyBannerView() {
        TapjoyGlu.show();
    }

    private void updateResultsInUi() {
    }
}
