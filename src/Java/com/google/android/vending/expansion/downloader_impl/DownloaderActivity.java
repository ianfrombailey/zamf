package com.google.android.vending.expansion.downloader_impl;

import android.content.Context;
import android.R;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.PendingIntent;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.content.res.Resources;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.net.Uri;
import android.os.AsyncTask;
import android.os.Bundle;
import android.os.Environment;
import android.os.Messenger;
import android.view.View;
import android.widget.Button;
import android.widget.ProgressBar;
import android.widget.TextView;
import com.glu.blammo.Blammo;
import com.google.android.vending.expansion.downloader.Constants;
import com.google.android.vending.expansion.downloader.DownloadProgressInfo;
import com.google.android.vending.expansion.downloader.DownloaderClientMarshaller;
import com.google.android.vending.expansion.downloader.DownloaderServiceMarshaller;
import com.google.android.vending.expansion.downloader.Helpers;
import com.google.android.vending.expansion.downloader.IDownloaderClient;
import com.google.android.vending.expansion.downloader.IDownloaderService;
import com.google.android.vending.expansion.downloader.IStub;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.FilenameFilter;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.channels.Channels;
import java.nio.channels.ReadableByteChannel;
import java.util.ArrayList;
import java.util.Date;
import java.util.Map;
import java.util.Properties;
import javax.xml.parsers.SAXParser;
import javax.xml.parsers.SAXParserFactory;
import org.xml.sax.Attributes;
import org.xml.sax.InputSource;
import org.xml.sax.SAXException;
import org.xml.sax.XMLReader;
import org.xml.sax.helpers.DefaultHandler;

public class DownloaderActivity extends Activity implements IDownloaderClient {
    private static final String DEBUG_KEY_PROPERTIES_URL = "PROPERTIES_URL";
    private static final String DEBUG_KEY_UPGRADE_URL = "UPGRADE_URL";
    private static final String KEY_BUILD_TYPE = "Glu-Market-Type";
    private static final String KEY_DEV_BUILD = "DEVELOPMENT_BUILD";
    private static final String KEY_OBB_ENABLED = "OBB_ENABLED";
    private static final String KEY_OBB_MAIN_FN = "OBB_MAIN_FILENAME";
    public static final String KEY_OBB_MAIN_FS = "Zamf-Data-SIZE";
    private static final String SHAREDPREF_CACHED_MSG_VER = "cached-msg-";
    private static final String SHAREDPREF_CACHED_NAG_VER = "cached-nag-";
    private static final String SHAREDPREF_CACHED_URL_VER = "cached-url-";
    private static final String SHAREDPREF_CACHED_VER = "cached-ver-";
    private static final String SHAREDPREF_LAST_PROP_UPDATE = "last-properties-update";
    private static final String SHAREDPREF_LAST_UPGR_CHECK = "last-upgrade-server-check";
    private static final String SHAREDPREF_NAME = "aui";
    private static final String SHAREDPREF_ONCE_SHOWN_VC = "once-shown-";
    private static final float SMOOTHING_FACTOR = 0.005f;
    private static final String TAG = "DownloaderActivity";
    private static final String VERSION = "3.6.2";
    private static SharedPreferences prefs;
    private static XAPKFile[] xAPKS;
    private TextView mAverageSpeed;
    private boolean mCancelValidation;
    private View mCellMessage;
    private View mDashboard;
    private IStub mDownloaderClientStub;
    private ProgressBar mPB;
    private Button mPauseButton;
    private TextView mProgressFraction;
    private TextView mProgressPercent;
    private IDownloaderService mRemoteService;
    private int mState;
    private boolean mStatePaused;
    private TextView mStatusText;
    private TextView mTimeRemaining;
    private Button mWiFiSettingsButton;
    private static boolean resourcesDownloaded = false;
    private static boolean gameLaunched = false;
    private static String DEBUG_PROPERTIES_URL = null;
    private static String DEBUG_UPGRADE_URL = null;
    private boolean ifRemoveObsolete = true;
    private ArrayList<String> upgradeVersionCode = new ArrayList<>();
    private ArrayList<String> upgradeVersionName = new ArrayList<>();
    private ArrayList<String> upgradeURL = new ArrayList<>();
    private ArrayList<String> upgradeNag = new ArrayList<>();
    private ArrayList<String> upgradeMessage = new ArrayList<>();

    private void setState(int newState) {
        if (this.mState != newState) {
            this.mState = newState;
            this.mStatusText.setText(Helpers.getDownloaderStringResourceIDFromState(newState, this));
        }
    }

    private void setButtonPausedState(boolean paused) {
        Resources resources = getApplicationContext().getResources();
        String packageName = getPackageName();
        this.mStatePaused = paused;
        int stringResourceID = paused ? resources.getIdentifier("string/text_button_resume", null, packageName) : resources.getIdentifier("string/text_button_pause", null, packageName);
        this.mPauseButton.setText(stringResourceID);
    }

    private static class XAPKFile {
        public final String mFileName;
        public final long mFileSize;
        public final boolean mIsMain;

        XAPKFile(boolean isMain, String fileName, long fileSize) {
            this.mIsMain = isMain;
            this.mFileName = fileName;
            this.mFileSize = fileSize;
        }
    }

    boolean expansionFilesDelivered() {
        XAPKFile[] arr$ = xAPKS;
        for (XAPKFile xf : arr$) {
            if (!Helpers.doesFileExist(this, xf.mFileName, xf.mFileSize, false)) {
                return false;
            }
        }
        return true;
    }

    public void removeObsolete() {
        File dir = new File(Helpers.getSaveFilePath(this));
        if (dir != null && dir.exists()) {
            File[] arr$ = dir.listFiles(new FilenameFilter() {
                @Override
                public boolean accept(File dir2, String name) {
                    return name.endsWith(".obb");
                }
            });
            for (File each : arr$) {
                each.delete();
            }
        }
    }

    void validateXAPKZipFiles() {
        AsyncTask<Object, DownloadProgressInfo, Boolean> validationTask = new AsyncTask<Object, DownloadProgressInfo, Boolean>() {
            @Override
            protected void onPreExecute() {
                Resources resources = DownloaderActivity.this.getApplicationContext().getResources();
                String packageName = DownloaderActivity.this.getPackageName();
                DownloaderActivity.this.mDashboard.setVisibility(0);
                DownloaderActivity.this.mCellMessage.setVisibility(8);
                DownloaderActivity.this.mStatusText.setText(resources.getIdentifier("string/text_verifying_download", null, packageName));
                DownloaderActivity.this.mPauseButton.setOnClickListener(new View.OnClickListener() {
                    @Override
                    public void onClick(View view) {
                        DownloaderActivity.this.mCancelValidation = true;
                    }
                });
                DownloaderActivity.this.mPauseButton.setText(resources.getIdentifier("string/text_button_cancel_verify", null, packageName));
                super.onPreExecute();
            }

            @Override
            protected Boolean doInBackground(Object... params) {
                XAPKFile[] arr$ = DownloaderActivity.xAPKS;
                for (XAPKFile xf : arr$) {
                    if (!Helpers.doesFileExist(DownloaderActivity.this, xf.mFileName, xf.mFileSize, false)) {
                        return false;
                    }
                }
                return true;
            }

            @Override
            protected void onProgressUpdate(DownloadProgressInfo... values) {
                DownloaderActivity.this.onDownloadProgress(values[0]);
                super.onProgressUpdate(values);
            }

            @Override
            protected void onPostExecute(Boolean result) {
                Resources resources = DownloaderActivity.this.getApplicationContext().getResources();
                String packageName = DownloaderActivity.this.getPackageName();
                if (result.booleanValue()) {
                    DownloaderActivity.this.mDashboard.setVisibility(0);
                    DownloaderActivity.this.mCellMessage.setVisibility(8);
                    DownloaderActivity.this.mStatusText.setText(resources.getIdentifier("string/text_validation_complete", null, packageName));
                    DownloaderActivity.this.mPauseButton.setText(R.string.ok);
                    Intent i = new Intent(DownloaderActivity.this.getApplicationContext(), Blammo.class);
                    String market = Helpers.GetProperty(DownloaderActivity.this.getApplicationContext(), DownloaderActivity.KEY_BUILD_TYPE);
                    if (market == null || !market.equals("amazon")) {
                        if (!DownloaderActivity.gameLaunched) {
                            DownloaderActivity.this.startActivity(i);
                            DownloaderActivity.gameLaunched = true;
                        } else {
                            Helpers.Log.i(DownloaderActivity.TAG, "Attempted to Launch Game again after launched once. Skipping...");
                        }
                        DownloaderActivity.this.finish();
                    } else {
                        DownloaderActivity.this.finish();
                        if (!DownloaderActivity.gameLaunched) {
                            DownloaderActivity.this.startActivity(i);
                            DownloaderActivity.gameLaunched = true;
                        }
                    }
                } else {
                    DownloaderActivity.this.mDashboard.setVisibility(0);
                    DownloaderActivity.this.mCellMessage.setVisibility(8);
                    DownloaderActivity.this.mStatusText.setText(resources.getIdentifier("string/text_validation_failed", null, packageName));
                    DownloaderActivity.this.mPauseButton.setOnClickListener(new View.OnClickListener() {
                        @Override
                        public void onClick(View view) {
                            DownloaderActivity.this.finish();
                        }
                    });
                    DownloaderActivity.this.mPauseButton.setText(R.string.cancel);
                }
                super.onPostExecute(result);
            }
        };
        validationTask.execute(new Object());
    }

    private void initializeDownloadUI() {
        Resources resources = getApplicationContext().getResources();
        String packageName = getPackageName();
        if (!resourcesDownloaded) {
            this.mDownloaderClientStub = DownloaderClientMarshaller.CreateStub(this, GDownloaderService.class);
        }
        setContentView(resources.getIdentifier("layout/main", null, packageName));
        this.mPB = (ProgressBar) findViewById(resources.getIdentifier("id/progressBar", null, packageName));
        this.mStatusText = (TextView) findViewById(resources.getIdentifier("id/statusText", null, packageName));
        this.mProgressFraction = (TextView) findViewById(resources.getIdentifier("id/progressAsFraction", null, packageName));
        this.mProgressPercent = (TextView) findViewById(resources.getIdentifier("id/progressAsPercentage", null, packageName));
        this.mAverageSpeed = (TextView) findViewById(resources.getIdentifier("id/progressAverageSpeed", null, packageName));
        this.mTimeRemaining = (TextView) findViewById(resources.getIdentifier("id/progressTimeRemaining", null, packageName));
        this.mDashboard = findViewById(resources.getIdentifier("id/downloaderDashboard", null, packageName));
        this.mCellMessage = findViewById(resources.getIdentifier("id/approveCellular", null, packageName));
        this.mPauseButton = (Button) findViewById(resources.getIdentifier("id/pauseButton", null, packageName));
        this.mWiFiSettingsButton = (Button) findViewById(resources.getIdentifier("id/wifiSettingsButton", null, packageName));
        this.mPauseButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                if (DownloaderActivity.this.mRemoteService != null) {
                    if (DownloaderActivity.this.mStatePaused) {
                        DownloaderActivity.this.mRemoteService.requestContinueDownload();
                    } else {
                        DownloaderActivity.this.mRemoteService.requestPauseDownload();
                    }
                    DownloaderActivity.this.setButtonPausedState(!DownloaderActivity.this.mStatePaused);
                }
            }
        });
        this.mWiFiSettingsButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                DownloaderActivity.this.startActivity(new Intent("android.settings.WIFI_SETTINGS"));
            }
        });
        Button resumeOnCell = (Button) findViewById(resources.getIdentifier("id/resumeOverCellular", null, packageName));
        resumeOnCell.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                DownloaderActivity.this.mRemoteService.setDownloadFlags(1);
                DownloaderActivity.this.mRemoteService.requestContinueDownload();
                DownloaderActivity.this.mCellMessage.setVisibility(8);
            }
        });
    }

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        gameLaunched = false;
        Helpers.TRUE_DEBUG = false;
        Helpers.DEBUG = Helpers.TRUE_DEBUG || new File(new StringBuilder().append(Environment.getExternalStorageDirectory().toString()).append("/.gludebug").toString()).exists();
        Helpers.Log.d(TAG, "AUnityInstaller Version: 3.6.2");
        if (Helpers.DEBUG) {
            try {
                Properties p = new Properties();
                FileInputStream fis = new FileInputStream(new File(Environment.getExternalStorageDirectory().toString() + "/.gludebug"));
                p.load(fis);
                String url = p.getProperty(DEBUG_KEY_PROPERTIES_URL);
                if (url != null && !url.equals("")) {
                    DEBUG_PROPERTIES_URL = url;
                }
                String url2 = p.getProperty(DEBUG_KEY_UPGRADE_URL);
                if (url2 != null && !url2.equals("")) {
                    DEBUG_UPGRADE_URL = url2;
                }
                fis.close();
            } catch (Exception e) {
            }
        }
        checkDynamic();
    }

    private void finishOnCreate() {
        String temp = Helpers.GetProperty(this, KEY_OBB_ENABLED);
        boolean obbEnabled = temp != null ? Boolean.parseBoolean(temp) : false;
        String temp2 = Helpers.GetProperty(this, "OBB_MAIN_FILENAME");
        String mainFN = temp2 != null ? temp2 : "main.obb";
        String temp3 = Helpers.GetProperty(this, KEY_OBB_MAIN_FS);
        String mainFS = temp3 != null ? temp3 : "1";
        if (!obbEnabled) {
            Intent i = new Intent(getApplicationContext(), Blammo.class);
            String market = Helpers.GetProperty(getApplicationContext(), KEY_BUILD_TYPE);
            if (market != null && market.equals("amazon")) {
                finish();
                startActivity(i);
                return;
            } else {
                startActivity(i);
                finish();
                return;
            }
        }
        xAPKS = new XAPKFile[1];
        xAPKS[0] = new XAPKFile(true, mainFN, Long.parseLong(mainFS));
        resourcesDownloaded = expansionFilesDelivered();
        if (!resourcesDownloaded) {
            if (this.ifRemoveObsolete) {
                removeObsolete();
            }
            try {
                Intent launchIntent = getIntent();
                Intent intentToLaunchThisActivityFromNotification = new Intent(this, getClass());
                intentToLaunchThisActivityFromNotification.setFlags(335544320);
                intentToLaunchThisActivityFromNotification.setAction(launchIntent.getAction());
                if (launchIntent.getCategories() != null) {
                    for (String category : launchIntent.getCategories()) {
                        intentToLaunchThisActivityFromNotification.addCategory(category);
                    }
                }
                PendingIntent pendingIntent = PendingIntent.getActivity(this, 0, intentToLaunchThisActivityFromNotification, PendingIntent.FLAG_UPDATE_CURRENT);
                int startResult = DownloaderClientMarshaller.startDownloadServiceIfRequired(this, pendingIntent, GDownloaderService.class);
                if (startResult != 0) {
                    initializeDownloadUI();
                    if (this.mDownloaderClientStub != null) {
                        this.mDownloaderClientStub.connect(this);
                        return;
                    }
                    return;
                }
            } catch (PackageManager.NameNotFoundException e) {
                Helpers.Log.e(TAG, "Cannot find own package! MAYDAY!");
                e.printStackTrace();
            }
        }
        initializeDownloadUI();
        validateXAPKZipFiles();
    }

    @Override
    protected void onResume() {
        if (this.mDownloaderClientStub != null) {
            this.mDownloaderClientStub.connect(this);
        }
        super.onResume();
    }

    @Override
    protected void onStop() {
        if (this.mDownloaderClientStub != null) {
            this.mDownloaderClientStub.disconnect(this);
        }
        super.onStop();
    }

    @Override
    public void onServiceConnected(Messenger m) {
        this.mRemoteService = DownloaderServiceMarshaller.CreateProxy(m);
        this.mRemoteService.onClientUpdated(this.mDownloaderClientStub.getMessenger());
    }

    @Override
    public void onDownloadStateChanged(int newState) {
        boolean paused;
        boolean indeterminate;
        setState(newState);
        boolean showDashboard = true;
        boolean showCellMessage = false;
        switch (newState) {
            case 1:
                paused = false;
                indeterminate = true;
                break;
            case 2:
            case 3:
                showDashboard = true;
                paused = false;
                indeterminate = true;
                break;
            case 4:
                paused = false;
                showDashboard = true;
                indeterminate = false;
                break;
            case 5:
                validateXAPKZipFiles();
                return;
            case 6:
            case 11:
            case 15:
            default:
                paused = true;
                indeterminate = true;
                showDashboard = true;
                break;
            case 7:
                paused = true;
                indeterminate = false;
                break;
            case 8:
            case 9:
                showDashboard = false;
                paused = true;
                indeterminate = false;
                showCellMessage = true;
                break;
            case 10:
            case 12:
                paused = true;
                indeterminate = false;
                break;
            case 13:
            case 14:
            case 16:
            case 17:
                paused = true;
                showDashboard = false;
                indeterminate = false;
                break;
        }
        int newDashboardVisibility = showDashboard ? 0 : 8;
        if (this.mDashboard.getVisibility() != newDashboardVisibility) {
            this.mDashboard.setVisibility(newDashboardVisibility);
        }
        int cellMessageVisibility = showCellMessage ? 0 : 8;
        if (this.mCellMessage.getVisibility() != cellMessageVisibility) {
            this.mCellMessage.setVisibility(cellMessageVisibility);
        }
        this.mPB.setIndeterminate(indeterminate);
        setButtonPausedState(paused);
    }

    @Override
    public void onDownloadProgress(DownloadProgressInfo progress) {
        Resources resources = getApplicationContext().getResources();
        String packageName = getPackageName();
        this.mAverageSpeed.setText(getString(resources.getIdentifier("string/kilobytes_per_second", null, packageName), new Object[]{Helpers.getSpeedString(progress.mCurrentSpeed)}));
        this.mTimeRemaining.setText(getString(resources.getIdentifier("string/time_remaining", null, packageName), new Object[]{Helpers.getTimeRemaining(progress.mTimeRemaining)}));
        progress.mOverallTotal = progress.mOverallTotal;
        this.mPB.setMax((int) (progress.mOverallTotal >> 8));
        this.mPB.setProgress((int) (progress.mOverallProgress >> 8));
        try {
            this.mProgressPercent.setText(Long.toString((progress.mOverallProgress * 100) / progress.mOverallTotal) + "%");
        } catch (Exception e) {
        }
        this.mProgressFraction.setText(Helpers.getDownloadProgressString(progress.mOverallProgress, progress.mOverallTotal));
    }

    @Override
    protected void onDestroy() {
        this.mCancelValidation = true;
        if (this.mDownloaderClientStub != null) {
            this.mDownloaderClientStub.disconnect(this);
            this.mDownloaderClientStub = null;
        }
        super.onDestroy();
    }

    private void checkDynamic() {
        prefs = getSharedPreferences(SHAREDPREF_NAME, 0);
        checkProperties();
    }

    private void checkProperties() {
        Helpers.Log.d(TAG, "checkProperties()");
        String packageName = getPackageName();
        getApplicationContext().getResources();
        try {
            final String versionCode = Integer.toString(getPackageManager().getPackageInfo(packageName, 0).versionCode);
            String buildType = Helpers.GetProperty(this, KEY_BUILD_TYPE);
            if (buildType == null) {
                buildType = "google";
            }
            String split = Helpers.GetProperty(this, KEY_OBB_ENABLED);
            String split2 = split != null ? (Boolean.parseBoolean(split) ? "split" : "full") : "full";
            String url = "http://gluservices.s3.amazonaws.com/DynamicProperties/" + packageName + Constants.FILENAME_SEQUENCE_SEPARATOR + buildType + Constants.FILENAME_SEQUENCE_SEPARATOR + split2 + "/" + versionCode + "/properties" + (Helpers.TRUE_DEBUG ? "-debug" : "") + ".dat";
            if (DEBUG_PROPERTIES_URL != null) {
                url = DEBUG_PROPERTIES_URL;
            }
            Helpers.Log.d(TAG, "Using URL: " + url);
            new AsyncTask<String, Object, Integer>() {
                @Override
                protected void onPreExecute() {
                }

                @Override
                protected Integer doInBackground(String... params) {
                    try {
                        URL sourceUrl = new URL(params[0]);
                        Helpers.Log.d(DownloaderActivity.TAG, "Checking modified time");
                        HttpURLConnection huc = (HttpURLConnection) sourceUrl.openConnection();
                        huc.setRequestMethod("HEAD");
                        huc.connect();
                        long lastModified = huc.getLastModified();
                        huc.disconnect();
                        if (lastModified == 0) {
                            Helpers.Log.d(DownloaderActivity.TAG, "File not found");
                            return -1;
                        }
                        Helpers.Log.d(DownloaderActivity.TAG, "Server File: " + lastModified + ": " + new Date(lastModified));
                        Helpers.Log.d(DownloaderActivity.TAG, "Local File: " + DownloaderActivity.prefs.getLong(DownloaderActivity.SHAREDPREF_LAST_PROP_UPDATE, -1L) + ": " + new Date(DownloaderActivity.prefs.getLong(DownloaderActivity.SHAREDPREF_LAST_PROP_UPDATE, -1L)));
                        if (lastModified != DownloaderActivity.prefs.getLong(DownloaderActivity.SHAREDPREF_LAST_PROP_UPDATE, -1L)) {
                            Helpers.Log.d(DownloaderActivity.TAG, "Downloading new properties file");
                            ReadableByteChannel rbc = Channels.newChannel(sourceUrl.openStream());
                            FileOutputStream fos = DownloaderActivity.this.openFileOutput("properties-" + versionCode + ".dat", 0);
                            fos.getChannel().transferFrom(rbc, 0L, 16777216L);
                            fos.close();
                            if (lastModified > 0) {
                                SharedPreferences.Editor edit = DownloaderActivity.prefs.edit();
                                edit.putLong(DownloaderActivity.SHAREDPREF_LAST_PROP_UPDATE, lastModified);
                                edit.commit();
                            }
                            return 1;
                        }
                        Helpers.Log.d(DownloaderActivity.TAG, "Timestamps match, using cached copy");
                        return 0;
                    } catch (Exception e) {
                        if (Helpers.DEBUG) {
                            e.printStackTrace();
                        }
                        return -1;
                    }
                }

                @Override
                protected void onPostExecute(Integer result) {
                    if (result != null) {
                        result.intValue();
                    }
                    DownloaderActivity.this.checkUpgrade();
                }
            }.execute(url);
        } catch (Exception e) {
            Helpers.Log.d(TAG, "Could not determine versions, skipping upgrade check");
            checkUpgrade();
        }
    }

    private void checkUpgrade() {
        Helpers.Log.d(TAG, "checkUpgrade()");
        final String packageName = getPackageName();
        final Resources resources = getApplicationContext().getResources();
        try {
            final String versionCode = Integer.toString(getPackageManager().getPackageInfo(packageName, 0).versionCode);
            final String versionName = getPackageManager().getPackageInfo(packageName, 0).versionName;
            Helpers.Log.d(TAG, "Current versionCode: " + versionCode);
            Helpers.Log.d(TAG, "Current versionName: " + versionName);
            if (prefs.getString(SHAREDPREF_CACHED_NAG_VER + versionName, prefs.getString(SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("enforce") && prefs.getBoolean(SHAREDPREF_CACHED_VER + versionName, prefs.getBoolean(SHAREDPREF_CACHED_VER + versionCode, false))) {
                Helpers.Log.d(TAG, "Enforcing Obsolete");
                DialogInterface.OnClickListener listener = new DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(DialogInterface dialog, int which) {
                        if (which == -1) {
                            Helpers.Log.d(DownloaderActivity.TAG, "Launching URL: " + DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionCode, "http//m.glu.com")));
                            Intent i = new Intent("android.intent.action.VIEW", Uri.parse(DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionCode, "http//m.glu.com"))));
                            DownloaderActivity.this.startActivity(i);
                            Helpers.Log.d(DownloaderActivity.TAG, "Killing Game");
                            DownloaderActivity.this.finish();
                            return;
                        }
                        if (which == -2) {
                            Helpers.Log.d(DownloaderActivity.TAG, "Killing Game");
                            DownloaderActivity.this.finish();
                        }
                    }
                };
                DialogInterface.OnCancelListener oclistener = new DialogInterface.OnCancelListener() {
                    @Override
                    public void onCancel(DialogInterface dialog) {
                        Helpers.Log.d(DownloaderActivity.TAG, "Killing Game");
                        DownloaderActivity.this.finish();
                    }
                };
                AlertDialog.Builder adb = new AlertDialog.Builder(DownloaderActivity.this);
                AlertDialog dialog = adb.create();
                dialog.setTitle(resources.getString(resources.getIdentifier("string/upgrade_title", null, packageName)));
                dialog.setOnCancelListener(oclistener);
                String message = prefs.getString(SHAREDPREF_CACHED_MSG_VER + versionName, prefs.getString(SHAREDPREF_CACHED_MSG_VER + versionCode, resources.getString(resources.getIdentifier("string/upgrade_force", null, packageName))));
                dialog.setMessage(message);
                dialog.setButton(-1, resources.getString(resources.getIdentifier("string/upgrade_button_upgrade", null, packageName)), listener);
                dialog.setButton(-2, resources.getString(resources.getIdentifier("string/upgrade_button_exit", null, packageName)), listener);
                Helpers.Log.d(TAG, "Show Popup");
                dialog.show();
                return;
            }
            String buildType = Helpers.GetProperty(this, KEY_BUILD_TYPE);
            if (buildType == null) {
                buildType = "google";
            }
            String url = "http://gluservices.s3.amazonaws.com/ForcedUpgrade/" + packageName + Constants.FILENAME_SEQUENCE_SEPARATOR + buildType + "/upgrade" + (Helpers.TRUE_DEBUG ? "-debug" : "") + ".xml";
            if (DEBUG_UPGRADE_URL != null) {
                url = DEBUG_UPGRADE_URL;
            }
            Helpers.Log.d(TAG, "Using URL: " + url);
            final Context context = this;
            new AsyncTask<String, Object, Integer>() {
                @Override
                protected void onPreExecute() {
                }

                @Override
                protected Integer doInBackground(String... params) {
                    String str;
                    try {
                        URL sourceUrl = new URL(params[0]);
                        Helpers.Log.d(DownloaderActivity.TAG, "Checking modified time");
                        HttpURLConnection huc = (HttpURLConnection) sourceUrl.openConnection();
                        huc.setRequestMethod("HEAD");
                        huc.connect();
                        long lastModified = huc.getLastModified();
                        huc.disconnect();
                        if (lastModified == 0) {
                            Helpers.Log.d(DownloaderActivity.TAG, "File not found");
                            return -1;
                        }
                        Helpers.Log.d(DownloaderActivity.TAG, "Server File: " + lastModified + ": " + new Date(lastModified));
                        Helpers.Log.d(DownloaderActivity.TAG, "Local File: " + DownloaderActivity.prefs.getLong(DownloaderActivity.SHAREDPREF_LAST_UPGR_CHECK, -1L) + ": " + new Date(DownloaderActivity.prefs.getLong(DownloaderActivity.SHAREDPREF_LAST_UPGR_CHECK, -1L)));
                        if (lastModified != DownloaderActivity.prefs.getLong(DownloaderActivity.SHAREDPREF_LAST_UPGR_CHECK, -1L)) {
                            Helpers.Log.d(DownloaderActivity.TAG, "Downloading new upgrade file");
                            SAXParserFactory spf = SAXParserFactory.newInstance();
                            SAXParser sp = spf.newSAXParser();
                            XMLReader xr = sp.getXMLReader();
                            UpgradeXMLHandler uxmlh = new UpgradeXMLHandler();
                            xr.setContentHandler(uxmlh);
                            xr.parse(new InputSource(sourceUrl.openStream()));
                            SharedPreferences.Editor edit = DownloaderActivity.prefs.edit();
                            if (lastModified > 0) {
                                edit.putLong(DownloaderActivity.SHAREDPREF_LAST_UPGR_CHECK, lastModified);
                            }
                            Map<String, ?> map = DownloaderActivity.prefs.getAll();
                            for (Map.Entry<String, ?> entry : map.entrySet()) {
                                Helpers.Log.d(DownloaderActivity.TAG, entry.getKey() + "/" + entry.getValue());
                                if (entry.getKey().startsWith(DownloaderActivity.SHAREDPREF_CACHED_VER) || entry.getKey().startsWith(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER) || entry.getKey().startsWith(DownloaderActivity.SHAREDPREF_CACHED_URL_VER) || entry.getKey().startsWith(DownloaderActivity.SHAREDPREF_CACHED_MSG_VER)) {
                                    edit.remove(entry.getKey());
                                }
                            }
                            for (int i = 0; i < DownloaderActivity.this.upgradeNag.size(); i++) {
                                StringBuilder sbAppend = new StringBuilder().append("Obsolete -");
                                if (DownloaderActivity.this.upgradeVersionName.get(i) != null) {
                                    str = " VN:" + ((String) DownloaderActivity.this.upgradeVersionName.get(i));
                                } else {
                                    str = "";
                                }
                                Helpers.Log.d(DownloaderActivity.TAG, sbAppend.append(str).append(DownloaderActivity.this.upgradeVersionCode.get(i) != null ? " VC:" + ((String) DownloaderActivity.this.upgradeVersionCode.get(i)) : "").toString());
                                if (DownloaderActivity.this.upgradeVersionName.get(i) != null) {
                                    edit.putBoolean(DownloaderActivity.SHAREDPREF_CACHED_VER + ((String) DownloaderActivity.this.upgradeVersionName.get(i)), true);
                                    edit.putString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + ((String) DownloaderActivity.this.upgradeVersionName.get(i)), (String) DownloaderActivity.this.upgradeNag.get(i));
                                    edit.putString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + ((String) DownloaderActivity.this.upgradeVersionName.get(i)), (String) DownloaderActivity.this.upgradeURL.get(i));
                                    edit.putString(DownloaderActivity.SHAREDPREF_CACHED_MSG_VER + ((String) DownloaderActivity.this.upgradeVersionName.get(i)), (String) DownloaderActivity.this.upgradeMessage.get(i));
                                }
                                if (DownloaderActivity.this.upgradeVersionCode.get(i) != null) {
                                    edit.putBoolean(DownloaderActivity.SHAREDPREF_CACHED_VER + ((String) DownloaderActivity.this.upgradeVersionCode.get(i)), true);
                                    edit.putString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + ((String) DownloaderActivity.this.upgradeVersionCode.get(i)), (String) DownloaderActivity.this.upgradeNag.get(i));
                                    edit.putString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + ((String) DownloaderActivity.this.upgradeVersionCode.get(i)), (String) DownloaderActivity.this.upgradeURL.get(i));
                                    edit.putString(DownloaderActivity.SHAREDPREF_CACHED_MSG_VER + ((String) DownloaderActivity.this.upgradeVersionCode.get(i)), (String) DownloaderActivity.this.upgradeMessage.get(i));
                                }
                            }
                            edit.commit();
                            return 1;
                        }
                        Helpers.Log.d(DownloaderActivity.TAG, "Timestamps match, using cached copy");
                        return 0;
                    } catch (Exception e) {
                        if (Helpers.DEBUG) {
                            e.printStackTrace();
                        }
                        Helpers.Log.d(DownloaderActivity.TAG, "Could Not Find Match");
                        return -1;
                    }
                }

                @Override
                protected void onPostExecute(Integer result) {
                    final boolean onWiFi;
                    int resultCode = result != null ? result.intValue() : -1;
                    if (resultCode == -1 || !DownloaderActivity.prefs.getBoolean(DownloaderActivity.SHAREDPREF_CACHED_VER + versionName, DownloaderActivity.prefs.getBoolean(DownloaderActivity.SHAREDPREF_CACHED_VER + versionCode, false))) {
                        Helpers.Log.d(DownloaderActivity.TAG, "Check Failed or Version Is Not Obsolete");
                        DownloaderActivity.this.finishOnCreate();
                        return;
                    }
                    if (resultCode == 0 && DownloaderActivity.prefs.getBoolean(DownloaderActivity.SHAREDPREF_CACHED_VER + versionName, DownloaderActivity.prefs.getBoolean(DownloaderActivity.SHAREDPREF_CACHED_VER + versionCode, false)) && DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("once") && DownloaderActivity.prefs.getBoolean(DownloaderActivity.SHAREDPREF_ONCE_SHOWN_VC + versionCode, false)) {
                        Helpers.Log.d(DownloaderActivity.TAG, "Already Displayed Nag For This Version");
                        DownloaderActivity.this.finishOnCreate();
                        return;
                    }
                    Helpers.Log.d(DownloaderActivity.TAG, "Version Is Obsolete - Display Popup");
                    if (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("wififorce")) {
                        ConnectivityManager cm = (ConnectivityManager) DownloaderActivity.this.getSystemService(Context.CONNECTIVITY_SERVICE);
                        NetworkInfo niWIFI = cm.getNetworkInfo(1);
                        onWiFi = niWIFI.isConnected();
                    } else {
                        onWiFi = false;
                    }
                    if (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("once")) {
                        SharedPreferences.Editor edit = DownloaderActivity.prefs.edit();
                        edit.putBoolean(DownloaderActivity.SHAREDPREF_ONCE_SHOWN_VC + versionCode, true);
                        edit.commit();
                    }
                    DialogInterface.OnClickListener listener2 = new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialog2, int which) {
                            if (which == -1) {
                                Helpers.Log.d(DownloaderActivity.TAG, "Launching URL: " + DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionCode, "http//m.glu.com")));
                                Intent i = new Intent("android.intent.action.VIEW", Uri.parse(DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_URL_VER + versionCode, "http//m.glu.com"))));
                                DownloaderActivity.this.startActivity(i);
                                Helpers.Log.d(DownloaderActivity.TAG, "Killing Game");
                                DownloaderActivity.this.finish();
                                return;
                            }
                            if (which == -2) {
                                if (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("force") || DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("enforce") || (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("wififorce") && onWiFi)) {
                                    Helpers.Log.d(DownloaderActivity.TAG, "Killing Game");
                                    DownloaderActivity.this.finish();
                                } else {
                                    dialog2.dismiss();
                                    Helpers.Log.d(DownloaderActivity.TAG, "Launch Game");
                                    DownloaderActivity.this.finishOnCreate();
                                }
                            }
                        }
                    };
                    DialogInterface.OnCancelListener oclistener2 = new DialogInterface.OnCancelListener() {
                        @Override
                        public void onCancel(DialogInterface dialog2) {
                            if (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("force") || DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("enforce") || (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("wififorce") && onWiFi)) {
                                Helpers.Log.d(DownloaderActivity.TAG, "Killing Game");
                                DownloaderActivity.this.finish();
                            } else {
                                dialog2.dismiss();
                                Helpers.Log.d(DownloaderActivity.TAG, "Launch Game");
                                DownloaderActivity.this.finishOnCreate();
                            }
                        }
                    };
                    AlertDialog.Builder adb2 = new AlertDialog.Builder(context);
                    AlertDialog dialog2 = adb2.create();
                    dialog2.setOnCancelListener(oclistener2);
                    dialog2.setTitle(resources.getString(resources.getIdentifier("string/upgrade_title", null, packageName)));
                    if (!DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("once")) {
                        if (!DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("always") && (!DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("wififorce") || onWiFi)) {
                            if (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("force") || DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("enforce") || (DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_NAG_VER + versionCode, "")).equals("wififorce") && onWiFi)) {
                                dialog2.setMessage(resources.getString(resources.getIdentifier("string/upgrade_force", null, packageName)));
                                dialog2.setButton(-1, resources.getString(resources.getIdentifier("string/upgrade_button_upgrade", null, packageName)), listener2);
                                dialog2.setButton(-2, resources.getString(resources.getIdentifier("string/upgrade_button_exit", null, packageName)), listener2);
                            }
                        } else {
                            dialog2.setMessage(resources.getString(resources.getIdentifier("string/upgrade_always", null, packageName)));
                            dialog2.setButton(-1, resources.getString(resources.getIdentifier("string/upgrade_button_upgrade", null, packageName)), listener2);
                            dialog2.setButton(-2, resources.getString(resources.getIdentifier("string/upgrade_button_launch", null, packageName)), listener2);
                        }
                    } else {
                        dialog2.setMessage(resources.getString(resources.getIdentifier("string/upgrade_once", null, packageName)));
                        dialog2.setButton(-1, resources.getString(resources.getIdentifier("string/upgrade_button_upgrade", null, packageName)), listener2);
                        dialog2.setButton(-2, resources.getString(resources.getIdentifier("string/upgrade_button_launch", null, packageName)), listener2);
                    }
                    if (!DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_MSG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_MSG_VER + versionCode, "")).equals("")) {
                        dialog2.setMessage(DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_MSG_VER + versionName, DownloaderActivity.prefs.getString(DownloaderActivity.SHAREDPREF_CACHED_MSG_VER + versionCode, "")));
                    }
                    Helpers.Log.d(DownloaderActivity.TAG, "Show Popup");
                    dialog2.show();
                }
            }.execute(url);
        } catch (Exception e) {
            Helpers.Log.d(TAG, "Could not determine versions, skipping upgrade check");
            finishOnCreate();
        }
    }

    public class UpgradeXMLHandler extends DefaultHandler {
        public UpgradeXMLHandler() {
        }

        @Override
        public void startElement(String uri, String localName, String qName, Attributes attributes) throws SAXException {
            if (localName.equals("obsolete")) {
                DownloaderActivity.this.upgradeVersionCode.add(attributes.getValue("versionCode"));
                DownloaderActivity.this.upgradeVersionName.add(attributes.getValue("versionName"));
                DownloaderActivity.this.upgradeURL.add(attributes.getValue("upgradeURL"));
                DownloaderActivity.this.upgradeNag.add(attributes.getValue("nag"));
                DownloaderActivity.this.upgradeMessage.add(attributes.getValue("message"));
            }
        }
    }
}
