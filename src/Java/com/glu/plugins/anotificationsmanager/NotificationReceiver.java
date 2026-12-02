package com.glu.plugins.anotificationsmanager;

import android.app.AlarmManager;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.support.v4.app.NotificationCompat;
import android.util.Log;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.net.HttpURLConnection;
import java.net.URL;
import java.text.DateFormat;
import java.text.SimpleDateFormat;
import java.util.Calendar;
import java.util.Date;
import java.util.Locale;

public class NotificationReceiver extends BroadcastReceiver {
    private static boolean DEBUG = false;
    private static boolean TRUE_DEBUG = false;
    private static SharedPreferences sprefs;

    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent != null) {
            sprefs = context.getSharedPreferences(ANotificationManager.SHAREDPREF_NAME, 0);
            if (sprefs.getBoolean(ANotificationManager.SHAREDPREF_KEY_ENABLED, true)) {
                TRUE_DEBUG = sprefs.getBoolean(ANotificationManager.SHAREDPREF_KEY_DEBUG, false);
                DEBUG = TRUE_DEBUG || new File(Environment.getExternalStorageDirectory().toString() + "/.gludebug").exists();
                Log("NotificationReceiver onReceive()");
                if (intent.getAction() != null && intent.getAction().equals("android.intent.action.BOOT_COMPLETED")) {
                    Log("Intent: android.intent.action.BOOT_COMPLETED");
                    scheduleAllAlarms(context);
                    return;
                }
                Bundle bundle = intent.getExtras();
                String message = bundle.getString("message");
                if (message != null) {
                    if (message.equals("servercheck")) {
                        CancelLegacyServerCheck(context);
                        ScheduleServerChecks(context);
                    } else {
                        if (message.equals("s3check")) {
                            readFromS3(context);
                            return;
                        }
                        long time = bundle.getLong("time");
                        String uri = bundle.getString("url");
                        String source = bundle.getString("source");
                        if (source == null) {
                            source = "game";
                        }
                        displayNotification(context, time, message, uri, source);
                    }
                }
            }
        }
    }

    private void scheduleAllAlarms(Context context) {
        Log("scheduleAllAlarms()");
        String log = sprefs.getString(ANotificationManager.SHAREDPREF_KEY_LOG, null);
        if (log != null) {
            String[] aLog = log.split(";");
            for (int i = 0; i < aLog.length; i++) {
                int firstPipe = aLog[i].indexOf("|");
                int secondPipe = aLog[i].indexOf("|", firstPipe + 1);
                int thirdPipe = aLog[i].indexOf("|", secondPipe + 1);
                Intent in = new Intent(context, NotificationReceiver.class);
                long time = Long.parseLong(aLog[i].substring(0, firstPipe));
                in.putExtra("time", time);
                in.putExtra("message", aLog[i].substring(firstPipe + 1, secondPipe));
                in.putExtra("url", aLog[i].substring(secondPipe + 1, thirdPipe));
                String source = aLog[i].substring(thirdPipe + 1);
                if (source.equals("true")) {
                    source = "s3";
                } else if (source.equals("false")) {
                    source = "game";
                }
                in.putExtra("source", source);
                PendingIntent pi = PendingIntent.getBroadcast(context, (int) time, in, PendingIntent.FLAG_UPDATE_CURRENT);
                AlarmManager am = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
                am.set(0, time, pi);
            }
        }
        ScheduleServerChecks(context);
    }

    private void readFromS3(final Context context) {
        Log("readFromS3()");
        String packageName = context.getPackageName();
        if (!sprefs.contains(ANotificationManager.SHAREDPREF_KEY_BUILD_TYPE)) {
            Log("Build type parameter not found");
            return;
        }
        final String S3_NOTIFICATION_URL = sprefs.getString(ANotificationManager.SHAREDPREF_KEY_SERVERURL, "http://gluservices.s3.amazonaws.com/PushNotifications2.0/" + packageName + "-" + sprefs.getString(ANotificationManager.SHAREDPREF_KEY_BUILD_TYPE, null) + "/notifications" + (TRUE_DEBUG ? "-debug" : "") + ".txt");
        try {
            new Thread() {
                @Override
                public void run() {
                    try {
                        NotificationReceiver.Log("Checking URL: " + S3_NOTIFICATION_URL);
                        URL url = new URL(S3_NOTIFICATION_URL);
                        HttpURLConnection huc = (HttpURLConnection) url.openConnection();
                        huc.setRequestMethod("HEAD");
                        huc.connect();
                        long lastModified = huc.getLastModified();
                        huc.disconnect();
                        if (lastModified == 0) {
                            NotificationReceiver.Log("File not found");
                            return;
                        }
                        NotificationReceiver.Log("Comparing modified time - server: " + new Date(lastModified) + " device: " + new Date(NotificationReceiver.sprefs.getLong(ANotificationManager.SHAREDPREF_KEY_LAST_UPDATE, -1L)));
                        if (lastModified == NotificationReceiver.sprefs.getLong(ANotificationManager.SHAREDPREF_KEY_LAST_UPDATE, -1L)) {
                            NotificationReceiver.Log("Skipping");
                            return;
                        }
                        Intent in = new Intent(context, NotificationReceiver.class);
                        AlarmManager am = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
                        String log = NotificationReceiver.sprefs.getString(ANotificationManager.SHAREDPREF_KEY_LOG, null);
                        if (log != null) {
                            String newLog = "";
                            String[] aLog = log.split(";");
                            for (int i2 = 0; i2 < aLog.length; i2++) {
                                int firstPipe = aLog[i2].indexOf("|");
                                long time2 = Long.parseLong(aLog[i2].substring(0, firstPipe));
                                if (aLog[i2].endsWith("s3") || aLog[i2].endsWith("true")) {
                                    PendingIntent pi = PendingIntent.getBroadcast(context, (int) time2, in, PendingIntent.FLAG_UPDATE_CURRENT);
                                    am.cancel(pi);
                                } else {
                                    newLog = newLog + aLog[i2] + ";";
                                }
                            }
                            SharedPreferences.Editor edit = NotificationReceiver.sprefs.edit();
                            if (newLog.equals("")) {
                                edit.remove(ANotificationManager.SHAREDPREF_KEY_LOG);
                            } else {
                                edit.putString(ANotificationManager.SHAREDPREF_KEY_LOG, newLog);
                            }
                            edit.commit();
                        }
                        URL url2 = new URL(S3_NOTIFICATION_URL);
                        BufferedReader buf = new BufferedReader(new InputStreamReader(url2.openStream()));
                        // entry: date|message|url|filter|localized messages|image url. the filter is an android id,
                        // v<version> to match or !v<version> to exclude.
                        for (String entry = buf.readLine(); entry != null; entry = buf.readLine()) {
                            NotificationReceiver.Log("Entry: " + entry);
                            String[] not = entry.split("\\|");
                            if (not.length < 2 || entry.startsWith("#")) {
                                NotificationReceiver.Log("Skipping");
                                continue;
                            }
                            if (not.length > 3) {
                                String aid = Settings.Secure.getString(context.getContentResolver(), Settings.Secure.ANDROID_ID);
                                String vn = "v" + context.getPackageManager().getPackageInfo(context.getPackageName(), 0).versionName;
                                String vc = "v" + context.getPackageManager().getPackageInfo(context.getPackageName(), 0).versionCode;
                                NotificationReceiver.Log("Comparing ANDROID_ID server: " + not[3] + " device: " + aid);
                                if (not[3].startsWith("v") || not[3].startsWith("!v")) {
                                    NotificationReceiver.Log("Comparing Version Name server: " + not[3] + " device: " + vn);
                                    NotificationReceiver.Log("Comparing Version Code server: " + not[3] + " device: " + vc);
                                }
                                boolean dontFilterCheckPassed = not[3].equals("");
                                boolean androidIdCheckPassed = not[3].equals(aid);
                                boolean versionMatchCheckPassed = not[3].startsWith("v") && (not[3].equals(vn) || not[3].equals(vc));
                                boolean versionDontMatchCheckPassed = not[3].startsWith("!v") && !not[3].equals("!" + vn)
                                    && !not[3].equals("!" + vc);
                                if (!dontFilterCheckPassed && !androidIdCheckPassed && !versionMatchCheckPassed
                                    && !versionDontMatchCheckPassed) {
                                    NotificationReceiver.Log("Skipping");
                                    continue;
                                }
                            }
                            // language;message;language+country;message... replaces the message
                            if (not.length > 4) {
                                String[] localized = not[4].split(";");
                                String language = Locale.getDefault().getLanguage();
                                String country = Locale.getDefault().getCountry().toLowerCase();
                                for (int i = 0; i < localized.length; i += 2) {
                                    NotificationReceiver.Log("Comparing language: " + language + " and country: " + country + " with: " + localized[i]);
                                    if (localized[i].equals(language) || localized[i].equals(language + country)) {
                                        not[1] = i + 1 < localized.length ? localized[i + 1] : "";
                                        break;
                                    }
                                }
                            }
                            if (not[1].trim().length() == 0) {
                                NotificationReceiver.Log("Empty message - skipping");
                                continue;
                            }
                            DateFormat df = new SimpleDateFormat("MM/dd/yyyy:HH:mm:sszzz");
                            Date d = df.parse(not[0].replace("PDT", "GMT-7").replace("PST", "GMT-8"));
                            Calendar cal = Calendar.getInstance();
                            cal.setTime(d);
                            long time = cal.getTimeInMillis();
                            NotificationReceiver.Log("Comparing notification time - server: " + new Date(time) + " device: " + new Date(System.currentTimeMillis()));
                            if (time > System.currentTimeMillis()) {
                                NotificationReceiver.Log("Scheduling new notification");
                                // a big picture, saved as <time>.png for the notification
                                if (not.length > 5 && not[5] != null && Build.VERSION.SDK_INT >= 16) {
                                    try {
                                        NotificationReceiver.Log("imageURL found: " + not[5] + " attempting to fetch...");
                                        Bitmap bigImage = NotificationReceiver.getBitmapFromURL(not[5]);
                                        if (bigImage != null) {
                                            File imageFile = new File(context.getFilesDir(), time + ".png");
                                            FileOutputStream imageFileStream = new FileOutputStream(imageFile);
                                            bigImage.compress(Bitmap.CompressFormat.PNG, 90, imageFileStream);
                                            imageFileStream.close();
                                        }
                                    } catch (Exception e) {
                                        NotificationReceiver.Log(e.toString());
                                    }
                                } else {
                                    NotificationReceiver.Log("No imageURL provided and/or API level is not at least 16. API: " + Build.VERSION.SDK_INT);
                                }
                                Intent in2 = new Intent(context, NotificationReceiver.class);
                                in2.putExtra("time", time);
                                in2.putExtra("message", not[1]);
                                in2.putExtra("url", not.length > 2 ? not[2] : "");
                                in2.putExtra("source", "s3");
                                PendingIntent pi2 = PendingIntent.getBroadcast(context, (int) time, in2, PendingIntent.FLAG_UPDATE_CURRENT);
                                am.set(AlarmManager.RTC_WAKEUP, time, pi2);
                                String log2 = NotificationReceiver.sprefs.getString(ANotificationManager.SHAREDPREF_KEY_LOG, "") + time + "|" + not[1] + "|"
                                    + (not.length > 2 ? not[2] : "") + "|s3" + ";";
                                SharedPreferences.Editor edit2 = NotificationReceiver.sprefs.edit();
                                edit2.putString(ANotificationManager.SHAREDPREF_KEY_LOG, log2);
                                edit2.commit();
                            } else {
                                NotificationReceiver.Log("Skipping");
                            }
                        }
                        buf.close();
                        if (lastModified > 0) {
                            SharedPreferences.Editor edit4 = NotificationReceiver.sprefs.edit();
                            edit4.putLong(ANotificationManager.SHAREDPREF_KEY_LAST_UPDATE, lastModified);
                            edit4.commit();
                        }
                    } catch (Exception e2) {
                        if (NotificationReceiver.DEBUG) {
                            e2.printStackTrace();
                        }
                    }
                }
            }.start();
        } catch (Exception e) {
            if (DEBUG) {
                e.printStackTrace();
            }
        }
    }

    private void displayNotification(Context context, long time, String message, String uri, String source) {
        PendingIntent contentIntent;
        Log("NotificationReceiver displayNotification( " + time + ", " + message + ", " + uri + ", " + source + " )");
        int iconID = 0;
        try {
            iconID = context.getResources().getIdentifier("app_icon", "drawable", context.getPackageName());
        } catch (Exception e) {
        }
        String app_name = "";
        try {
            app_name = context.getString(context.getResources().getIdentifier("app_name", "string", context.getPackageName()));
        } catch (Exception e2) {
        }
        if (uri != null && !uri.equals("")) {
            contentIntent = PendingIntent.getActivity(context, 0, new Intent("android.intent.action.VIEW", Uri.parse(uri)), 0);
        } else {
            contentIntent = PendingIntent.getActivity(context, 0, context.getPackageManager().getLaunchIntentForPackage(context.getPackageName()), 0);
        }
        Bitmap displayImage = null;
        NotificationCompat.Style style = null;
        File imageFile = new File(context.getFilesDir(), time + ".png");
        if (imageFile.exists()) {
            try {
                Log("imageURL png was downloaded. Setting up Style");
                displayImage = BitmapFactory.decodeFile(imageFile.getPath());
                Log("imageURL setting notification to bigPicture");
                style = new NotificationCompat.BigPictureStyle().bigPicture(displayImage).setSummaryText(message);
                imageFile.delete();
            } catch (Exception e3) {
                Log(e3.toString());
                e3.printStackTrace();
                displayImage = null;
            }
        } else {
            Log("imageURL cannot find file");
        }
        if (displayImage == null) {
            style = new NotificationCompat.BigTextStyle().bigText(message);
        }
        NotificationCompat.Builder nb = new NotificationCompat.Builder(context).setSmallIcon(iconID).setContentTitle(app_name).setTicker(message).setContentText(message).setWhen(time).setDefaults(-1).setAutoCancel(true).setStyle(style).setContentIntent(contentIntent);
        if ((source.equals("s3") || source.equals("gwallet")) && time < System.currentTimeMillis() - 43200000) {
            Log("Skipping old server notification");
        } else {
            ((NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE)).notify((int) time, nb.build());
        }
        String log = sprefs.getString(ANotificationManager.SHAREDPREF_KEY_LOG, null);
        if (log != null) {
            String newLog = "";
            String[] aLog = log.split(";");
            for (int i = 0; i < aLog.length; i++) {
                if (!aLog[i].startsWith(String.valueOf(time))) {
                    newLog = newLog + aLog[i] + ";";
                }
            }
            SharedPreferences.Editor edit = sprefs.edit();
            if (newLog.equals("")) {
                edit.remove(ANotificationManager.SHAREDPREF_KEY_LOG);
            } else {
                edit.putString(ANotificationManager.SHAREDPREF_KEY_LOG, newLog);
            }
            edit.commit();
        }
    }

    private static Bitmap getBitmapFromURL(String src) {
        try {
            URL url = new URL(src);
            HttpURLConnection connection = (HttpURLConnection) url.openConnection();
            connection.setDoInput(true);
            connection.connect();
            InputStream input = connection.getInputStream();
            return BitmapFactory.decodeStream(input);
        } catch (Exception e) {
            Log(e.toString());
            return null;
        }
    }

    private static void Log(String msg) {
        if (DEBUG) {
            Log.d("ANotificationManager", msg);
        }
    }

    private static void ScheduleServerChecks(Context context) {
        Log("ScheduleServerChecks()");
        AlarmManager am = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
        Intent i = new Intent(context, NotificationReceiver.class);
        i.putExtra("message", "s3check");
        PendingIntent pi = PendingIntent.getBroadcast(context, 1, i, PendingIntent.FLAG_UPDATE_CURRENT);
        am.setInexactRepeating(0, System.currentTimeMillis() + 1000, DEBUG ? 60000L : 3600000L, pi);
    }

    private static void CancelLegacyServerCheck(Context context) {
        Log("CancelLegacyServerCheck()");
        AlarmManager am = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
        Intent i = new Intent(context, NotificationReceiver.class);
        PendingIntent pi = PendingIntent.getBroadcast(context, 0, i, PendingIntent.FLAG_UPDATE_CURRENT);
        am.cancel(pi);
    }
}
