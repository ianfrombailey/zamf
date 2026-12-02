package com.google.android.vending.expansion.downloader.impl;

import android.app.AlarmManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.net.wifi.WifiManager;
import android.os.Handler;
import android.os.IBinder;
import android.os.Messenger;
import android.os.SystemClock;
import android.provider.Settings;
import com.google.android.gms.maps.model.BitmapDescriptorFactory;
import com.google.android.vending.expansion.downloader.Constants;
import com.google.android.vending.expansion.downloader.DownloadProgressInfo;
import com.google.android.vending.expansion.downloader.DownloaderServiceMarshaller;
import com.google.android.vending.expansion.downloader.Helpers;
import com.google.android.vending.expansion.downloader.IDownloaderService;
import com.google.android.vending.expansion.downloader.IStub;
import com.google.android.vending.licensing.AESObfuscator;
import com.google.android.vending.licensing.APKExpansionPolicy;
import com.google.android.vending.licensing.LicenseChecker;
import com.google.android.vending.licensing.LicenseCheckerCallback;
import com.google.android.vending.licensing.Policy;
import java.io.File;
import java.net.URL;
import java.net.URLConnection;

public abstract class DownloaderService extends CustomIntentService implements IDownloaderService {
    public static final String ACTION_DOWNLOADS_CHANGED = "downloadsChanged";
    public static final String ACTION_DOWNLOAD_COMPLETE = "lvldownloader.intent.action.DOWNLOAD_COMPLETE";
    public static final String ACTION_DOWNLOAD_STATUS = "lvldownloader.intent.action.DOWNLOAD_STATUS";
    public static final int CONTROL_PAUSED = 1;
    public static final int CONTROL_RUN = 0;
    public static final int DOWNLOAD_REQUIRED = 2;
    public static final String EXTRA_FILE_NAME = "downloadId";
    public static final String EXTRA_IS_WIFI_REQUIRED = "isWifiRequired";
    public static final String EXTRA_MESSAGE_HANDLER = "EMH";
    public static final String EXTRA_PACKAGE_NAME = "EPN";
    public static final String EXTRA_PENDING_INTENT = "EPI";
    public static final String EXTRA_STATUS_CURRENT_FILE_SIZE = "CFS";
    public static final String EXTRA_STATUS_CURRENT_PROGRESS = "CFP";
    public static final String EXTRA_STATUS_STATE = "ESS";
    public static final String EXTRA_STATUS_TOTAL_PROGRESS = "TFP";
    public static final String EXTRA_STATUS_TOTAL_SIZE = "ETS";
    public static final String KEY_OBB_BASE_URL = "OBB_BASE_URL";
    public static final String KEY_OBB_MAIN_FN = "OBB_MAIN_FILENAME";
    private static final String LOG_TAG = "DownloaderService";
    public static final int LVL_CHECK_REQUIRED = 1;
    private static String MAIN_EXPANSION_FILE_NAME;
    private static String MAIN_EXPANSION_FILE_URL;
    public static final int NETWORK_CANNOT_USE_ROAMING = 5;
    public static final int NETWORK_MOBILE = 1;
    public static final int NETWORK_NO_CONNECTION = 2;
    public static final int NETWORK_OK = 1;
    public static final int NETWORK_RECOMMENDED_UNUSABLE_DUE_TO_SIZE = 4;
    public static final int NETWORK_TYPE_DISALLOWED_BY_REQUESTOR = 6;
    public static final int NETWORK_UNUSABLE_DUE_TO_SIZE = 3;
    public static final int NETWORK_WIFI = 2;
    public static final int NO_DOWNLOAD_REQUIRED = 0;
    public static final String SHAREDPREF_KEY_DL_TYPE_PER_VERSION = "dl-type-";
    public static final String SHAREDPREF_NAME = "ajt";
    private static final float SMOOTHING_FACTOR = 0.005f;
    public static final int STATUS_CANCELED = 490;
    public static final int STATUS_CANNOT_RESUME = 489;
    public static final int STATUS_DEVICE_NOT_FOUND_ERROR = 499;
    public static final int STATUS_FILE_ALREADY_EXISTS_ERROR = 488;
    public static final int STATUS_FILE_DELIVERED_INCORRECTLY = 487;
    public static final int STATUS_FILE_ERROR = 492;
    public static final int STATUS_FORBIDDEN = 403;
    public static final int STATUS_HTTP_DATA_ERROR = 495;
    public static final int STATUS_HTTP_EXCEPTION = 496;
    public static final int STATUS_INSUFFICIENT_SPACE_ERROR = 498;
    public static final int STATUS_PAUSED_BY_APP = 193;
    public static final int STATUS_PENDING = 190;
    public static final int STATUS_QUEUED_FOR_WIFI = 196;
    public static final int STATUS_RUNNING = 192;
    public static final int STATUS_SUCCESS = 200;
    public static final int STATUS_TOO_MANY_REDIRECTS = 497;
    public static final int STATUS_UNHANDLED_HTTP_CODE = 494;
    public static final int STATUS_UNHANDLED_REDIRECT = 493;
    public static final int STATUS_UNKNOWN_ERROR = 491;
    public static final int STATUS_WAITING_FOR_NETWORK = 195;
    public static final int STATUS_WAITING_TO_RETRY = 194;
    private static final String TEMP_EXT = ".tmp";
    public static final int VISIBILITY_HIDDEN = 2;
    public static final int VISIBILITY_VISIBLE = 0;
    public static final int VISIBILITY_VISIBLE_NOTIFY_COMPLETED = 1;
    static boolean originalCalled = false;
    private static boolean sIsRunning;
    private PendingIntent mAlarmIntent;
    float mAverageDownloadSpeed;
    long mBytesAtSample;
    long mBytesSoFar;
    private Messenger mClientMessenger;
    private BroadcastReceiver mConnReceiver;
    private ConnectivityManager mConnectivityManager;
    private int mControl;
    int mFileCount;
    private boolean mIsAtLeast3G;
    private boolean mIsAtLeast4G;
    private boolean mIsCellularConnection;
    private boolean mIsConnected;
    private boolean mIsFailover;
    private boolean mIsRoaming;
    long mMillisecondsAtSample;
    private DownloadNotification mNotification;
    private PackageInfo mPackageInfo;
    private PendingIntent mPendingIntent;
    private final Messenger mServiceMessenger;
    private final IStub mServiceStub;
    private boolean mStateChanged;
    private int mStatus;
    long mTotalLength;
    private WifiManager mWifiManager;

    public abstract String getAlarmReceiverClassName();

    public abstract String[] getPublicKey();

    public abstract byte[] getSALT();

    public DownloaderService() {
        super("LVLDownloadService");
        this.mServiceStub = DownloaderServiceMarshaller.CreateStub(this);
        this.mServiceMessenger = this.mServiceStub.getMessenger();
    }

    public static boolean isStatusInformational(int status) {
        return status >= 100 && status < 200;
    }

    public static boolean isStatusSuccess(int status) {
        return status >= 200 && status < 300;
    }

    public static boolean isStatusError(int status) {
        return status >= 400 && status < 600;
    }

    public static boolean isStatusClientError(int status) {
        return status >= 400 && status < 500;
    }

    public static boolean isStatusServerError(int status) {
        return status >= 500 && status < 600;
    }

    public static boolean isStatusCompleted(int status) {
        return (status >= 200 && status < 300) || (status >= 400 && status < 600);
    }

    @Override
    public IBinder onBind(Intent paramIntent) {
        Helpers.Log.d(Constants.TAG, "Service Bound");
        return this.mServiceMessenger.getBinder();
    }

    public boolean isWiFi() {
        return this.mIsConnected && !this.mIsCellularConnection;
    }

    private void updateNetworkType(int type, int subType) {
        switch (type) {
            case 0:
                this.mIsCellularConnection = true;
                switch (subType) {
                    case 1:
                    case 2:
                    case 4:
                    case 7:
                    case 11:
                        this.mIsAtLeast3G = false;
                        this.mIsAtLeast4G = false;
                        break;
                    case 3:
                    case 5:
                    case 6:
                    case 8:
                    case 9:
                    case 10:
                        this.mIsAtLeast3G = true;
                        this.mIsAtLeast4G = false;
                        break;
                    case 12:
                    default:
                        this.mIsCellularConnection = false;
                        this.mIsAtLeast3G = false;
                        this.mIsAtLeast4G = false;
                        break;
                    case 13:
                    case 14:
                    case 15:
                        this.mIsAtLeast3G = true;
                        this.mIsAtLeast4G = true;
                        break;
                }
                break;
            case 1:
            case 7:
            case 9:
                this.mIsCellularConnection = false;
                this.mIsAtLeast3G = false;
                this.mIsAtLeast4G = false;
                break;
            case 6:
                this.mIsCellularConnection = true;
                this.mIsAtLeast3G = true;
                this.mIsAtLeast4G = true;
                break;
        }
    }

    private void updateNetworkState(NetworkInfo info) {
        boolean isConnected = this.mIsConnected;
        boolean isFailover = this.mIsFailover;
        boolean isCellularConnection = this.mIsCellularConnection;
        boolean isRoaming = this.mIsRoaming;
        boolean isAtLeast3G = this.mIsAtLeast3G;
        if (info != null) {
            this.mIsRoaming = info.isRoaming();
            this.mIsFailover = info.isFailover();
            this.mIsConnected = info.isConnected();
            updateNetworkType(info.getType(), info.getSubtype());
        } else {
            this.mIsRoaming = false;
            this.mIsFailover = false;
            this.mIsConnected = false;
            updateNetworkType(-1, -1);
        }
        this.mStateChanged = (!this.mStateChanged && isConnected == this.mIsConnected && isFailover == this.mIsFailover && isCellularConnection == this.mIsCellularConnection && isRoaming == this.mIsRoaming && isAtLeast3G == this.mIsAtLeast3G) ? false : true;
        if (this.mStateChanged) {
            Helpers.Log.v(LOG_TAG, "Network state changed: ");
            Helpers.Log.v(LOG_TAG, "Starting State: " + (isConnected ? "Connected " : "Not Connected ") + (isCellularConnection ? "Cellular " : "WiFi ") + (isRoaming ? "Roaming " : "Local ") + (isAtLeast3G ? "3G+ " : "<3G "));
            Helpers.Log.v(LOG_TAG, "Ending State: " + (this.mIsConnected ? "Connected " : "Not Connected ") + (this.mIsCellularConnection ? "Cellular " : "WiFi ") + (this.mIsRoaming ? "Roaming " : "Local ") + (this.mIsAtLeast3G ? "3G+ " : "<3G "));
            if (isServiceRunning()) {
                if (this.mIsRoaming) {
                    this.mStatus = STATUS_WAITING_FOR_NETWORK;
                    this.mControl = 1;
                } else if (this.mIsCellularConnection) {
                    DownloadsDB db = DownloadsDB.getDB(this);
                    int flags = db.getFlags();
                    if ((flags & 1) == 0) {
                        this.mStatus = STATUS_QUEUED_FOR_WIFI;
                        this.mControl = 1;
                    }
                }
            }
        }
    }

    void pollNetworkState() {
        if (this.mConnectivityManager == null) {
            this.mConnectivityManager = (ConnectivityManager) getSystemService(Context.CONNECTIVITY_SERVICE);
        }
        if (this.mWifiManager == null) {
            this.mWifiManager = (WifiManager) getSystemService(Context.WIFI_SERVICE);
        }
        if (this.mConnectivityManager == null) {
            Helpers.Log.w(Constants.TAG, "couldn't get connectivity manager to poll network state");
        } else {
            NetworkInfo activeInfo = this.mConnectivityManager.getActiveNetworkInfo();
            updateNetworkState(activeInfo);
        }
    }

    private static boolean isLVLCheckRequired(DownloadsDB db, PackageInfo pi) {
        return db.mVersionCode != pi.versionCode;
    }

    private static synchronized boolean isServiceRunning() {
        return sIsRunning;
    }

    private static synchronized void setServiceRunning(boolean isRunning) {
        sIsRunning = isRunning;
    }

    public static int startDownloadServiceIfRequired(Context context, Intent intent, Class<?> serviceClass) throws PackageManager.NameNotFoundException {
        PendingIntent pendingIntent = (PendingIntent) intent.getParcelableExtra(EXTRA_PENDING_INTENT);
        return startDownloadServiceIfRequired(context, pendingIntent, serviceClass);
    }

    public static int startDownloadServiceIfRequired(Context context, PendingIntent pendingIntent, Class<?> serviceClass) throws PackageManager.NameNotFoundException {
        String packageName = serviceClass.getPackage().getName();
        String className = serviceClass.getName();
        return startDownloadServiceIfRequired(context, pendingIntent, packageName, className);
    }

    public static int startDownloadServiceIfRequired(Context context, PendingIntent pendingIntent, String classPackage, String className) throws PackageManager.NameNotFoundException {
        PackageInfo pi = context.getPackageManager().getPackageInfo(context.getPackageName(), 0);
        int status = 0;
        DownloadsDB db = DownloadsDB.getDB(context);
        if (isLVLCheckRequired(db, pi)) {
            status = 1;
        }
        if (db.mStatus == 0) {
            DownloadInfo[] infos = db.getDownloads();
            if (infos != null) {
                for (DownloadInfo info : infos) {
                    if (!Helpers.doesFileExist(context, info.mFileName, info.mTotalBytes, true)) {
                        status = 2;
                        db.updateStatus(-1);
                        break;
                    }
                }
            }
        } else {
            status = 2;
        }
        switch (status) {
            case 1:
            case 2:
                Intent fileIntent = new Intent();
                fileIntent.setClassName(context, className);
                fileIntent.putExtra(EXTRA_PENDING_INTENT, pendingIntent);
                context.startService(fileIntent);
            default:
                return status;
        }
    }

    @Override
    public void requestAbortDownload() {
        this.mControl = 1;
        this.mStatus = 490;
    }

    @Override
    public void requestPauseDownload() {
        this.mControl = 1;
        this.mStatus = STATUS_PAUSED_BY_APP;
    }

    @Override
    public void setDownloadFlags(int flags) {
        DownloadsDB.getDB(this).updateFlags(flags);
    }

    @Override
    public void requestContinueDownload() {
        if (this.mControl == 1) {
            this.mControl = 0;
        }
        Intent fileIntent = new Intent(this, getClass());
        fileIntent.putExtra(EXTRA_PENDING_INTENT, this.mPendingIntent);
        startService(fileIntent);
    }

    private class LVLRunnable implements Runnable {
        final Context mContext;
        final String mOverrideFile;
        final String mOverrideURL;

        LVLRunnable(Context context, PendingIntent intent, String overrideURL, String overrideFile) {
            this.mContext = context;
            DownloaderService.this.mPendingIntent = intent;
            this.mOverrideURL = overrideURL;
            this.mOverrideFile = overrideFile;
        }

        @Override
        public void run() {
            DownloaderService.setServiceRunning(true);
            DownloaderService.this.mNotification.onDownloadStateChanged(2);
            String deviceId = Settings.Secure.getString(this.mContext.getContentResolver(), "android_id");
            final APKExpansionPolicy aep = new APKExpansionPolicy(this.mContext, new AESObfuscator(DownloaderService.this.getSALT(), this.mContext.getPackageName(), deviceId));
            aep.resetPolicy();
            LicenseChecker checker = new LicenseChecker(this.mContext, aep, DownloaderService.this.getPublicKey());
            checker.checkAccess(new LicenseCheckerCallback() {
                private void originalAllow(int reason, boolean failed) {
                    String currentFileName;
                    int count = aep.getExpansionURLCount();
                    if (failed || count == 0) {
                        count = 1;
                        failed = true;
                        Helpers.Log.i(DownloaderService.LOG_TAG, "Setting Count = " + count);
                    }
                    DownloadsDB db = DownloadsDB.getDB(LVLRunnable.this.mContext);
                    int status = 0;
                    Helpers.Log.i(DownloaderService.LOG_TAG, "Count = " + count);
                    if (count != 0) {
                        for (int i = 0; i < count; i++) {
                            if (failed) {
                                currentFileName = LVLRunnable.this.mOverrideFile;
                            } else {
                                currentFileName = aep.getExpansionFileName(i);
                            }
                            Helpers.Log.i(DownloaderService.LOG_TAG, "FileName = " + currentFileName);
                            if (currentFileName != null) {
                                DownloadInfo di = new DownloadInfo(i, currentFileName, LVLRunnable.this.mContext.getPackageName());
                                long fileSize = -1;
                                if (failed) {
                                    try {
                                        URL url = new URL(LVLRunnable.this.mOverrideURL + LVLRunnable.this.mOverrideFile);
                                        URLConnection conn = url.openConnection();
                                        fileSize = conn.getContentLength();
                                        Helpers.Log.i(DownloaderService.LOG_TAG, "fileSize = " + fileSize);
                                    } catch (Exception e) {
                                        Helpers.Log.i(DownloaderService.LOG_TAG, "ERORR!!! NO FILE FOR PLAN C, check URL ?" + fileSize);
                                    }
                                } else {
                                    fileSize = aep.getExpansionFileSize(i);
                                }
                                if (DownloaderService.this.handleFileUpdated(db, i, currentFileName, fileSize)) {
                                    status |= -1;
                                    di.resetDownload();
                                    if (failed) {
                                        di.mUri = LVLRunnable.this.mOverrideURL + LVLRunnable.this.mOverrideFile;
                                    } else {
                                        di.mUri = aep.getExpansionURL(i);
                                    }
                                    di.mTotalBytes = fileSize;
                                    di.mStatus = status;
                                    db.updateDownload(di);
                                } else {
                                    Helpers.Log.i(DownloaderService.LOG_TAG, "handleFileUpdated Failed");
                                    DownloadInfo dbdi = db.getDownloadInfoByFileName(di.mFileName);
                                    if (dbdi == null) {
                                        Helpers.Log.d(DownloaderService.LOG_TAG, "file " + di.mFileName + " found. Not downloading.");
                                        di.mStatus = 200;
                                        di.mTotalBytes = fileSize;
                                        di.mCurrentBytes = fileSize;
                                        if (failed) {
                                            di.mUri = LVLRunnable.this.mOverrideURL + LVLRunnable.this.mOverrideFile;
                                        } else {
                                            di.mUri = aep.getExpansionURL(i);
                                        }
                                        db.updateDownload(di);
                                    } else if (dbdi.mStatus != 200) {
                                        Helpers.Log.i(DownloaderService.LOG_TAG, "!STATUS_SUCCESS");
                                        if (failed) {
                                            di.mUri = LVLRunnable.this.mOverrideURL + LVLRunnable.this.mOverrideFile;
                                        } else {
                                            dbdi.mUri = aep.getExpansionURL(i);
                                        }
                                        db.updateDownload(dbdi);
                                        status |= -1;
                                    }
                                }
                            }
                        }
                    }
                    try {
                        PackageInfo pi = LVLRunnable.this.mContext.getPackageManager().getPackageInfo(LVLRunnable.this.mContext.getPackageName(), 0);
                        db.updateMetadata(pi.versionCode, status);
                        Class<?> serviceClass = DownloaderService.this.getClass();
                        switch (DownloaderService.startDownloadServiceIfRequired(LVLRunnable.this.mContext, DownloaderService.this.mPendingIntent, serviceClass)) {
                            case 0:
                                Helpers.Log.i(DownloaderService.LOG_TAG, "NO_DOWNLOAD_REQUIRED");
                                DownloaderService.this.mNotification.onDownloadStateChanged(5);
                                return;
                            case 1:
                                Helpers.Log.i(DownloaderService.LOG_TAG, "LVL_CHECK_REQUIRED");
                                Helpers.Log.e(DownloaderService.LOG_TAG, "In LVL checking loop!");
                                originalAllow(reason, true);
                                return;
                            case 2:
                                Helpers.Log.i(DownloaderService.LOG_TAG, "DOWNLOAD_REQUIRED: " + (failed ? "c" : "b"));
                                String vc = Integer.toString(DownloaderService.this.getPackageManager().getPackageInfo(DownloaderService.this.getPackageName(), 0).versionCode);
                                SharedPreferences prefs = DownloaderService.this.getSharedPreferences(DownloaderService.SHAREDPREF_NAME, 0);
                                SharedPreferences.Editor edit = prefs.edit();
                                edit.putString(DownloaderService.SHAREDPREF_KEY_DL_TYPE_PER_VERSION + vc, failed ? "ccc" : "bbb");
                                edit.commit();
                                return;
                            default:
                                return;
                        }
                    } catch (PackageManager.NameNotFoundException e1) {
                        e1.printStackTrace();
                        throw new RuntimeException("Error with getting information from package name");
                    }
                }

                @Override
                public void allow(int reason) {
                    try {
                        Helpers.Log.i(DownloaderService.LOG_TAG, "allow");
                        originalAllow(reason, false);
                    } finally {
                        DownloaderService.setServiceRunning(false);
                    }
                }

                @Override
                public void dontAllow(int reason) {
                    try {
                        switch (reason) {
                            case Policy.RETRY:
                                if (DownloaderService.originalCalled) {
                                    DownloaderService.this.mNotification.onDownloadStateChanged(14);
                                } else {
                                    originalAllow(reason, true);
                                    DownloaderService.originalCalled = true;
                                }
                                break;
                            case Policy.NOT_LICENSED:
                                Helpers.Log.i(DownloaderService.LOG_TAG, "NOT_LICENSED");
                                if (DownloaderService.originalCalled) {
                                    DownloaderService.this.mNotification.onDownloadStateChanged(13);
                                } else {
                                    originalAllow(reason, true);
                                    DownloaderService.originalCalled = true;
                                }
                                break;
                        }
                    } finally {
                        DownloaderService.setServiceRunning(false);
                    }
                }

                @Override
                public void applicationError(int errorCode) {
                    try {
                        Helpers.Log.i(DownloaderService.LOG_TAG, "applicationError");
                        if (DownloaderService.originalCalled) {
                            DownloaderService.this.mNotification.onDownloadStateChanged(14);
                        } else {
                            originalAllow(errorCode, true);
                            DownloaderService.originalCalled = true;
                        }
                    } finally {
                        DownloaderService.setServiceRunning(false);
                    }
                }
            });
        }
    }

    public void updateLVL(Context context) {
        Context c = context.getApplicationContext();
        Handler h = new Handler(c.getMainLooper());
        h.post(new LVLRunnable(c, this.mPendingIntent, MAIN_EXPANSION_FILE_URL, MAIN_EXPANSION_FILE_NAME));
    }

    public boolean handleFileUpdated(DownloadsDB db, int index, String filename, long fileSize) {
        String oldFile;
        DownloadInfo di = db.getDownloadInfoByFileName(filename);
        if (di != null && (oldFile = di.mFileName) != null) {
            if (filename.equals(oldFile)) {
                return false;
            }
            String deleteFile = Helpers.generateSaveFileName(this, oldFile);
            File f = new File(deleteFile);
            if (f.exists()) {
                f.delete();
            }
        }
        return Helpers.doesFileExist(this, filename, fileSize, true) ? false : true;
    }

    private void scheduleAlarm(long wakeUp) {
        AlarmManager alarms = (AlarmManager) getSystemService(Context.ALARM_SERVICE);
        if (alarms == null) {
            Helpers.Log.e(Constants.TAG, "couldn't get alarm manager");
            return;
        }
        Helpers.Log.v(Constants.TAG, "scheduling retry in " + wakeUp + "ms");
        String className = getAlarmReceiverClassName();
        Intent intent = new Intent(Constants.ACTION_RETRY);
        intent.putExtra(EXTRA_PENDING_INTENT, this.mPendingIntent);
        intent.setClassName(getPackageName(), className);
        this.mAlarmIntent = PendingIntent.getBroadcast(this, 0, intent, 1073741824);
        alarms.set(0, System.currentTimeMillis() + wakeUp, this.mAlarmIntent);
    }

    private void cancelAlarms() {
        if (this.mAlarmIntent != null) {
            AlarmManager alarms = (AlarmManager) getSystemService(Context.ALARM_SERVICE);
            if (alarms == null) {
                Helpers.Log.e(Constants.TAG, "couldn't get alarm manager");
            } else {
                alarms.cancel(this.mAlarmIntent);
                this.mAlarmIntent = null;
            }
        }
    }

    private class InnerBroadcastReceiver extends BroadcastReceiver {
        final Service mService;

        InnerBroadcastReceiver(Service service) {
            this.mService = service;
        }

        @Override
        public void onReceive(Context context, Intent intent) {
            DownloaderService.this.pollNetworkState();
            if (DownloaderService.this.mStateChanged && !DownloaderService.isServiceRunning()) {
                Helpers.Log.d(Constants.TAG, "InnerBroadcastReceiver Called");
                Intent fileIntent = new Intent(context, this.mService.getClass());
                fileIntent.putExtra(DownloaderService.EXTRA_PENDING_INTENT, DownloaderService.this.mPendingIntent);
                context.startService(fileIntent);
            }
        }
    }

    @Override
    protected void onHandleIntent(Intent intent) {
        setServiceRunning(true);
        try {
            DownloadsDB db = DownloadsDB.getDB(this);
            PendingIntent pendingIntent = (PendingIntent) intent.getParcelableExtra(EXTRA_PENDING_INTENT);
            if (pendingIntent != null) {
                this.mNotification.setClientIntent(pendingIntent);
                this.mPendingIntent = pendingIntent;
            } else if (this.mPendingIntent != null) {
                this.mNotification.setClientIntent(this.mPendingIntent);
            } else {
                Helpers.Log.e(LOG_TAG, "Downloader started in bad state without notification intent.");
                return;
            }
            if (isLVLCheckRequired(db, this.mPackageInfo)) {
                updateLVL(this);
                return;
            }
            DownloadInfo[] infos = db.getDownloads();
            this.mBytesSoFar = 0L;
            this.mTotalLength = 0L;
            this.mFileCount = infos.length;
            for (DownloadInfo info : infos) {
                if (info.mStatus == 200 && !Helpers.doesFileExist(this, info.mFileName, info.mTotalBytes, true)) {
                    info.mStatus = 0;
                    info.mCurrentBytes = 0L;
                }
                this.mTotalLength += info.mTotalBytes;
                this.mBytesSoFar += info.mCurrentBytes;
            }
            pollNetworkState();
            if (this.mConnReceiver == null) {
                this.mConnReceiver = new InnerBroadcastReceiver(this);
                IntentFilter intentFilter = new IntentFilter("android.net.conn.CONNECTIVITY_CHANGE");
                intentFilter.addAction("android.net.wifi.WIFI_STATE_CHANGED");
                registerReceiver(this.mConnReceiver, intentFilter);
            }
            for (DownloadInfo info2 : infos) {
                long startingCount = info2.mCurrentBytes;
                if (info2.mTotalBytes == -1) {
                    Helpers.Log.i(LOG_TAG, "DB info maybe be out of date, updating now.");
                    try {
                        URL url = new URL(MAIN_EXPANSION_FILE_URL + MAIN_EXPANSION_FILE_NAME);
                        URLConnection conn = url.openConnection();
                        info2.mTotalBytes = conn.getContentLength();
                        this.mTotalLength = info2.mTotalBytes + (this.mTotalLength == -1 ? 1 : 0);
                        Helpers.Log.i(LOG_TAG, "info.mTotalBytes now = " + info2.mTotalBytes);
                    } catch (Exception e) {
                        Helpers.Log.i(LOG_TAG, "ERORR!!! NO FILE FOR PLAN C, check URL ?" + MAIN_EXPANSION_FILE_URL + MAIN_EXPANSION_FILE_NAME);
                    }
                    db.updateDownload(info2);
                }
                if (info2.mStatus != 200) {
                    DownloadThread dt = new DownloadThread(info2, this, this.mNotification);
                    cancelAlarms();
                    scheduleAlarm(Constants.ACTIVE_THREAD_WATCHDOG);
                    dt.run();
                    cancelAlarms();
                }
                db.updateFromDb(info2);
                boolean setWakeWatchdog = false;
                int notifyStatus;
                switch (info2.mStatus) {
                    case STATUS_PAUSED_BY_APP:
                        notifyStatus = 7;
                        break;
                    case STATUS_WAITING_TO_RETRY:
                    case STATUS_WAITING_FOR_NETWORK:
                        notifyStatus = 6;
                        setWakeWatchdog = true;
                        break;
                    case STATUS_QUEUED_FOR_WIFI:
                        if (this.mWifiManager == null || this.mWifiManager.isWifiEnabled()) {
                            notifyStatus = 9;
                            setWakeWatchdog = true;
                        } else {
                            notifyStatus = 8;
                            setWakeWatchdog = true;
                        }
                        break;
                    case 200:
                        this.mBytesSoFar += info2.mCurrentBytes - startingCount;
                        db.updateMetadata(this.mPackageInfo.versionCode, 0);
                        continue;
                    case STATUS_FORBIDDEN:
                        updateLVL(this);
                        return;
                    case STATUS_FILE_DELIVERED_INCORRECTLY:
                        notifyStatus = 11;
                        info2.mCurrentBytes = 0L;
                        db.updateDownload(info2);
                        setWakeWatchdog = true;
                        break;
                    case 490:
                        notifyStatus = 16;
                        setWakeWatchdog = true;
                        break;
                    case 498:
                        notifyStatus = 15;
                        setWakeWatchdog = true;
                        break;
                    case 499:
                        notifyStatus = 12;
                        setWakeWatchdog = true;
                        break;
                    default:
                        notifyStatus = 17;
                        break;
                }
                if (setWakeWatchdog) {
                    scheduleAlarm(60000L);
                } else {
                    cancelAlarms();
                }
                this.mNotification.onDownloadStateChanged(notifyStatus);
                return;
            }
            this.mNotification.onDownloadStateChanged(5);
        } finally {
            setServiceRunning(false);
        }
    }

    @Override
    public void onDestroy() {
        if (this.mConnReceiver != null) {
            unregisterReceiver(this.mConnReceiver);
            this.mConnReceiver = null;
        }
        this.mServiceStub.disconnect(this);
        super.onDestroy();
    }

    public int getNetworkAvailabilityState(DownloadsDB db) {
        if (this.mIsConnected) {
            if (!this.mIsCellularConnection) {
                return 1;
            }
            int flags = db.mFlags;
            if (this.mIsRoaming) {
                return 5;
            }
            return (flags & 1) == 0 ? 6 : 1;
        }
        return 2;
    }

    @Override
    public void onCreate() {
        super.onCreate();
        try {
            this.mPackageInfo = getPackageManager().getPackageInfo(getPackageName(), 0);
            ApplicationInfo ai = getApplicationInfo();
            CharSequence applicationLabel = getPackageManager().getApplicationLabel(ai);
            this.mNotification = new DownloadNotification(this, applicationLabel);
            String temp = Helpers.GetProperty(this, KEY_OBB_BASE_URL);
            if (temp != null) {
                MAIN_EXPANSION_FILE_URL = temp;
            }
            String temp2 = Helpers.GetProperty(this, KEY_OBB_MAIN_FN);
            if (temp2 != null) {
                MAIN_EXPANSION_FILE_NAME = temp2;
            }
        } catch (PackageManager.NameNotFoundException e) {
            e.printStackTrace();
        }
    }

    public static long getMaxBytesOverMobile(Context context) {
        return 2147483647L;
    }

    public static long getRecommendedMaxBytesOverMobile(Context context) {
        return 2147483647L;
    }

    public static class GenerateSaveFileError extends Exception {
        private static final long serialVersionUID = 3465966015408936540L;
        String mMessage;
        int mStatus;

        public GenerateSaveFileError(int status, String message) {
            this.mStatus = status;
            this.mMessage = message;
        }
    }

    public String generateTempSaveFileName(String fileName) {
        String path = Helpers.getSaveFilePath(this) + File.separator + fileName + TEMP_EXT;
        return path;
    }

    public String generateSaveFile(String filename, long filesize) throws GenerateSaveFileError {
        String path = generateTempSaveFileName(filename);
        File expPath = new File(path);
        if (!Helpers.isExternalMediaMounted()) {
            Helpers.Log.d(Constants.TAG, "External media not mounted: " + path);
            throw new GenerateSaveFileError(499, "external media is not yet mounted");
        }
        if (expPath.exists()) {
            Helpers.Log.d(Constants.TAG, "File already exists: " + path);
            throw new GenerateSaveFileError(488, "requested destination file already exists");
        }
        if (Helpers.getAvailableBytes(Helpers.getFilesystemRoot(path)) < filesize) {
            throw new GenerateSaveFileError(498, "insufficient space on external storage");
        }
        return path;
    }

    public String getLogMessageForNetworkError(int networkError) {
        switch (networkError) {
            case 2:
                return "no network connection available";
            case 3:
                return "download size exceeds limit for mobile network";
            case 4:
                return "download size exceeds recommended limit for mobile network";
            case 5:
                return "download cannot use the current network connection because it is roaming";
            case 6:
                return "download was requested to not use the current network type";
            default:
                return "unknown error with network connectivity";
        }
    }

    public int getControl() {
        return this.mControl;
    }

    public int getStatus() {
        return this.mStatus;
    }

    public void notifyUpdateBytes(long totalBytesSoFar) {
        long timeRemaining;
        long currentTime = SystemClock.uptimeMillis();
        if (0 != this.mMillisecondsAtSample) {
            long timePassed = currentTime - this.mMillisecondsAtSample;
            long bytesInSample = totalBytesSoFar - this.mBytesAtSample;
            float currentSpeedSample = bytesInSample / timePassed;
            if (BitmapDescriptorFactory.HUE_RED != this.mAverageDownloadSpeed) {
                this.mAverageDownloadSpeed = (SMOOTHING_FACTOR * currentSpeedSample) + (0.995f * this.mAverageDownloadSpeed);
            } else {
                this.mAverageDownloadSpeed = currentSpeedSample;
            }
            timeRemaining = (long) ((this.mTotalLength - totalBytesSoFar) / this.mAverageDownloadSpeed);
        } else {
            timeRemaining = -1;
        }
        this.mMillisecondsAtSample = currentTime;
        this.mBytesAtSample = totalBytesSoFar;
        this.mNotification.onDownloadProgress(new DownloadProgressInfo(this.mTotalLength, totalBytesSoFar, timeRemaining, this.mAverageDownloadSpeed));
    }

    @Override
    protected boolean shouldStop() {
        DownloadsDB db = DownloadsDB.getDB(this);
        return db.mStatus == 0;
    }

    @Override
    public void requestDownloadStatus() {
        this.mNotification.resendState();
    }

    @Override
    public void onClientUpdated(Messenger clientMessenger) {
        this.mClientMessenger = clientMessenger;
        this.mNotification.setMessenger(this.mClientMessenger);
    }
}
