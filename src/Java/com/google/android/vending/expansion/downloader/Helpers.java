package com.google.android.vending.expansion.downloader;

import android.content.Context;
import android.content.res.Resources;
import android.os.Environment;
import android.os.StatFs;
import android.os.SystemClock;
import java.io.File;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.Properties;
import java.util.Random;
import java.util.TimeZone;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import javax.crypto.Cipher;
import javax.crypto.CipherInputStream;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.SecretKeySpec;

public class Helpers {
    private static Properties p;
    public static boolean TRUE_DEBUG = false;
    public static boolean DEBUG = false;
    public static Random sRandom = new Random(SystemClock.uptimeMillis());
    private static final Pattern CONTENT_DISPOSITION_PATTERN = Pattern.compile("attachment;\\s*filename\\s*=\\s*\"([^\"]*)\"");

    public static class Log {
        public static final int ASSERT = 7;
        public static final int VERBOSE = 2;

        public static int d(String tag, String msg) {
            if (Helpers.DEBUG) {
                return android.util.Log.d("AUnityInstaller - " + tag, msg);
            }
            return -1;
        }

        public static int e(String tag, String msg) {
            if (Helpers.DEBUG) {
                return android.util.Log.e("AUnityInstaller - " + tag, msg);
            }
            return -1;
        }

        public static int e(String tag, String msg, Throwable tr) {
            if (Helpers.DEBUG) {
                return android.util.Log.e("AUnityInstaller - " + tag, msg, tr);
            }
            return -1;
        }

        public static int i(String tag, String msg) {
            if (Helpers.DEBUG) {
                return android.util.Log.i("AUnityInstaller - " + tag, msg);
            }
            return -1;
        }

        public static int v(String tag, String msg) {
            if (Helpers.DEBUG) {
                return android.util.Log.v("AUnityInstaller - " + tag, msg);
            }
            return -1;
        }

        public static int w(String tag, String msg) {
            if (Helpers.DEBUG) {
                return android.util.Log.w("AUnityInstaller - " + tag, msg);
            }
            return -1;
        }

        public static int w(String tag, String msg, Throwable tr) {
            if (Helpers.DEBUG) {
                return android.util.Log.w("AUnityInstaller - " + tag, msg, tr);
            }
            return -1;
        }

        public static boolean isLoggable(String tag, int level) {
            if (Helpers.DEBUG) {
                return android.util.Log.isLoggable("AUnityInstaller - " + tag, level);
            }
            return false;
        }

        public static int println(int priority, String tag, String msg) {
            if (Helpers.DEBUG) {
                return android.util.Log.println(priority, "AUnityInstaller - " + tag, msg);
            }
            return -1;
        }
    }

    private Helpers() {
    }

    static String parseContentDisposition(String contentDisposition) {
        try {
            Matcher m = CONTENT_DISPOSITION_PATTERN.matcher(contentDisposition);
            if (m.find()) {
                return m.group(1);
            }
        } catch (IllegalStateException e) {
        }
        return null;
    }

    public static File getFilesystemRoot(String path) {
        File cache = Environment.getDownloadCacheDirectory();
        if (!path.startsWith(cache.getPath())) {
            File external = Environment.getExternalStorageDirectory();
            if (path.startsWith(external.getPath())) {
                return external;
            }
            throw new IllegalArgumentException("Cannot determine filesystem root for " + path);
        }
        return cache;
    }

    public static boolean isExternalMediaMounted() {
        if (Environment.getExternalStorageState().equals("mounted")) {
            return true;
        }
        Log.d(Constants.TAG, "no external storage");
        return false;
    }

    public static long getAvailableBytes(File root) {
        StatFs stat = new StatFs(root.getPath());
        long availableBlocks = ((long) stat.getAvailableBlocks()) - 4;
        return ((long) stat.getBlockSize()) * availableBlocks;
    }

    public static boolean isFilenameValid(String filename) {
        String filename2 = filename.replaceFirst("/+", "/");
        return filename2.startsWith(Environment.getDownloadCacheDirectory().toString()) || filename2.startsWith(Environment.getExternalStorageDirectory().toString());
    }

    static void deleteFile(String path) {
        try {
            File file = new File(path);
            file.delete();
        } catch (Exception e) {
            Log.w(Constants.TAG, "file: '" + path + "' couldn't be deleted", e);
        }
    }

    public static String getDownloadProgressString(long overallProgress, long overallTotal) {
        String str;
        try {
            if (overallTotal == 0) {
                Log.e(Constants.TAG, "Notification called when total is zero");
                str = "";
            } else {
                str = String.format("%.2f", Float.valueOf(overallProgress / 1048576.0f)) + "MB /" + String.format("%.2f", Float.valueOf(overallTotal / 1048576.0f)) + "MB";
            }
            return str;
        } catch (ClassCastException e) {
            return "";
        }
    }

    public static String getDownloadProgressStringNotification(long overallProgress, long overallTotal) {
        if (overallTotal != 0) {
            return getDownloadProgressString(overallProgress, overallTotal) + " (" + getDownloadProgressPercent(overallProgress, overallTotal) + ")";
        }
        Log.e(Constants.TAG, "Notification called when total is zero");
        return "";
    }

    public static String getDownloadProgressPercent(long overallProgress, long overallTotal) {
        String str;
        try {
            if (overallTotal == 0) {
                Log.e(Constants.TAG, "Notification called when total is zero");
                str = "";
            } else {
                str = Long.toString((100 * overallProgress) / overallTotal) + "%";
            }
            return str;
        } catch (ClassCastException e) {
            return "";
        }
    }

    public static String getSpeedString(float bytesPerMillisecond) {
        try {
            return String.format("%.2f", Float.valueOf((1000.0f * bytesPerMillisecond) / 1024.0f));
        } catch (ClassCastException e) {
            return "0";
        }
    }

    public static String getTimeRemaining(long durationInMilliseconds) {
        SimpleDateFormat sdf;
        if (durationInMilliseconds > 3600000) {
            sdf = new SimpleDateFormat("HH:mm", Locale.getDefault());
        } else {
            sdf = new SimpleDateFormat("mm:ss", Locale.getDefault());
        }
        return sdf.format(new Date(durationInMilliseconds - ((long) TimeZone.getDefault().getRawOffset())));
    }

    public static String getExpansionAPKFileName(Context c, boolean mainFile, int versionCode) {
        return (mainFile ? "main." : "patch.") + versionCode + "." + c.getPackageName() + ".obb";
    }

    public static String generateSaveFileName(Context c, String fileName) {
        String path = getSaveFilePath(c) + File.separator + fileName;
        return path;
    }

    public static String getSaveFilePath(Context c) {
        File root = Environment.getExternalStorageDirectory();
        String path = root.toString() + Constants.EXP_PATH + c.getPackageName();
        return path;
    }

    public static boolean doesFileExist(Context c, String fileName, long fileSize, boolean deleteFileOnMismatch) {
        File fileForNewFile = new File(generateSaveFileName(c, fileName));
        if (fileForNewFile.exists()) {
            if (fileForNewFile.length() == fileSize) {
                return true;
            }
            if (deleteFileOnMismatch) {
                fileForNewFile.delete();
            }
        }
        return false;
    }

    public static int getDownloaderStringResourceIDFromState(int state, Context c) {
        String packageName = c.getApplicationContext().getPackageName();
        Resources resources = c.getApplicationContext().getResources();
        switch (state) {
            case 1:
                return resources.getIdentifier("string/state_idle", null, packageName);
            case 2:
                return resources.getIdentifier("string/state_fetching_url", null, packageName);
            case 3:
                return resources.getIdentifier("string/state_connecting", null, packageName);
            case 4:
                return resources.getIdentifier("string/state_downloading", null, packageName);
            case 5:
                return resources.getIdentifier("string/state_completed", null, packageName);
            case 6:
                return resources.getIdentifier("string/state_paused_network_unavailable", null, packageName);
            case 7:
                return resources.getIdentifier("string/state_paused_by_request", null, packageName);
            case 8:
                return resources.getIdentifier("string/state_paused_wifi_disabled", null, packageName);
            case 9:
                return resources.getIdentifier("string/state_paused_need_cellular_permission", null, packageName);
            case 10:
                return resources.getIdentifier("string/state_paused_roaming", null, packageName);
            case 11:
                return resources.getIdentifier("string/state_paused_network_setup_failure", null, packageName);
            case 12:
                return resources.getIdentifier("string/state_paused_sdcard_unavailable", null, packageName);
            case 13:
                return resources.getIdentifier("string/state_failed_unlicensed", null, packageName);
            case 14:
                return resources.getIdentifier("string/state_failed_fetching_url", null, packageName);
            case 15:
                return resources.getIdentifier("string/state_failed_sdcard_full", null, packageName);
            case 16:
                return resources.getIdentifier("string/state_failed_cancelled", null, packageName);
            default:
                return resources.getIdentifier("state_unknown", "string", packageName);
        }
    }

    public static String GetProperty(Context c, String key) {
        Log.d(Constants.TAG, "GetProperty( " + key + " )");
        if (p == null) {
            Log.d(Constants.TAG, "Initializing properties");
            p = new Properties();
            try {
                byte[] skey = {-87, -52, 54, -72, 14, -98, 92, 37, -108, 125, -128, -42, 118, -93, -10, 56};
                byte[] iv = {-5, 49, 4, -65, -56, -37, 77, -37, -69, -50, 44, 56, -25, -128, -42, 126};
                Cipher cipher = Cipher.getInstance("AES/CBC/PKCS5Padding");
                cipher.init(2, new SecretKeySpec(skey, "AES"), new IvParameterSpec(iv));
                p.load(new CipherInputStream(c.getResources().openRawResource(c.getResources().getIdentifier("raw/properties", null, c.getPackageName())), cipher));
            } catch (Exception e) {
                Log.e(Constants.TAG, "Failed to load properties");
                if (DEBUG) {
                    e.printStackTrace();
                }
            }
        }
        Log.d(Constants.TAG, "Found: " + p.getProperty(key));
        return p.getProperty(key);
    }
}
