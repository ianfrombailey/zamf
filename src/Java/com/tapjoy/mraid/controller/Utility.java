package com.tapjoy.mraid.controller;

import android.R;
import android.annotation.TargetApi;
import android.app.AlertDialog;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.provider.CalendarContract;
import android.text.TextUtils;
import android.util.Log;
import android.webkit.JavascriptInterface;
import android.widget.ListAdapter;
import android.widget.SimpleAdapter;
import android.widget.Toast;
import com.tapjoy.TJAdUnitConstants;
import com.tapjoy.TapjoyLog;
import com.tapjoy.mraid.view.MraidView;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Calendar;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import org.json.JSONException;
import org.json.JSONObject;

@TargetApi(14)
public class Utility extends Abstract {
    private static final String TAG = "MRAID Utility";
    private Assets mAssetController;
    private Display mDisplayController;
    private MraidLocation mLocationController;
    private Network mNetworkController;
    private MraidSensor mSensorController;

    public Utility(MraidView adView, Context context) {
        super(adView, context);
        this.mAssetController = new Assets(adView, context);
        this.mDisplayController = new Display(adView, context);
        this.mLocationController = new MraidLocation(adView, context);
        this.mNetworkController = new Network(adView, context);
        this.mSensorController = new MraidSensor(adView, context);
        adView.addJavascriptInterface(this.mAssetController, "MRAIDAssetsControllerBridge");
        adView.addJavascriptInterface(this.mDisplayController, "MRAIDDisplayControllerBridge");
        adView.addJavascriptInterface(this.mLocationController, "MRAIDLocationControllerBridge");
        adView.addJavascriptInterface(this.mNetworkController, "MRAIDNetworkControllerBridge");
        adView.addJavascriptInterface(this.mSensorController, "MRAIDSensorControllerBridge");
    }

    public void init(float density) {
        String injection = "window.mraidview.fireChangeEvent({ state: 'default', network: '" + this.mNetworkController.getNetwork() + "', size: " + this.mDisplayController.getSize() + ", placement: '" + this.mMraidView.getPlacementType() + "', maxSize: " + this.mDisplayController.getMaxSize() + ",expandProperties: " + this.mDisplayController.getMaxSize() + ", screenSize: " + this.mDisplayController.getScreenSize() + ", defaultPosition: { x:" + ((int) (this.mMraidView.getLeft() / density)) + ", y: " + ((int) (this.mMraidView.getTop() / density)) + ", width: " + ((int) (this.mMraidView.getWidth() / density)) + ", height: " + ((int) (this.mMraidView.getHeight() / density)) + " }, orientation:" + this.mDisplayController.getOrientation() + "," + getSupports() + ",viewable:true });";
        Log.d(TAG, "init: injection: " + injection);
        this.mMraidView.injectMraidJavaScript(injection);
        ready();
    }

    private String getSupports() {
        String supports = "supports: [ 'level-1', 'level-2', 'screen', 'orientation', 'network'";
        boolean p = this.mLocationController.allowLocationServices() && (this.mContext.checkCallingOrSelfPermission("android.permission.ACCESS_COARSE_LOCATION") == 0 || this.mContext.checkCallingOrSelfPermission("android.permission.ACCESS_FINE_LOCATION") == 0);
        if (p) {
            supports = supports + ", 'location'";
        }
        boolean p2 = this.mContext.checkCallingOrSelfPermission("android.permission.SEND_SMS") == 0;
        if (p2) {
            supports = supports + ", 'sms'";
        }
        boolean p3 = this.mContext.checkCallingOrSelfPermission("android.permission.CALL_PHONE") == 0;
        if (p3) {
            supports = supports + ", 'phone'";
        }
        boolean p4 = this.mContext.checkCallingOrSelfPermission("android.permission.WRITE_CALENDAR") == 0 && this.mContext.checkCallingOrSelfPermission("android.permission.READ_CALENDAR") == 0 && Build.VERSION.SDK_INT >= 14;
        if (p4) {
            supports = supports + ", 'calendar'";
        }
        String supports2 = (((supports + ", 'video'") + ", 'audio'") + ", 'map'") + ", 'email' ]";
        TapjoyLog.d(TAG, "getSupports: " + supports2);
        return supports2;
    }

    public void ready() {
        this.mMraidView.injectMraidJavaScript("mraid.setState(\"" + this.mMraidView.getState() + "\");");
        this.mMraidView.injectMraidJavaScript("mraidview.fireReadyEvent();");
    }

    @JavascriptInterface
    public void sendSMS(String recipient, String body) {
        TapjoyLog.d(TAG, "sendSMS: recipient: " + recipient + " body: " + body);
        Intent sendIntent = new Intent("android.intent.action.VIEW");
        sendIntent.putExtra("address", recipient);
        sendIntent.putExtra("sms_body", body);
        sendIntent.setType("vnd.android-dir/mms-sms");
        sendIntent.addFlags(268435456);
        this.mContext.startActivity(sendIntent);
    }

    @JavascriptInterface
    public void sendMail(String recipient, String subject, String body) {
        TapjoyLog.d(TAG, "sendMail: recipient: " + recipient + " subject: " + subject + " body: " + body);
        Intent i = new Intent("android.intent.action.SEND");
        i.setType("plain/text");
        i.putExtra("android.intent.extra.EMAIL", new String[]{recipient});
        i.putExtra("android.intent.extra.SUBJECT", subject);
        i.putExtra("android.intent.extra.TEXT", body);
        i.addFlags(268435456);
        this.mContext.startActivity(i);
    }

    private String createTelUrl(String number) {
        if (TextUtils.isEmpty(number)) {
            return null;
        }
        StringBuilder sb = new StringBuilder("tel:");
        sb.append(number);
        return sb.toString();
    }

    @JavascriptInterface
    public void makeCall(String number) {
        TapjoyLog.d(TAG, "makeCall: number: " + number);
        String url = createTelUrl(number);
        if (url == null) {
            this.mMraidView.raiseError("Bad Phone Number", "makeCall");
            return;
        }
        Intent i = new Intent("android.intent.action.CALL", Uri.parse(url.toString()));
        i.addFlags(268435456);
        this.mContext.startActivity(i);
    }

    @JavascriptInterface
    public void mraidCreateEvent(String properties) {
        String description = null;
        String location = null;
        String summary = null;
        String status = null;
        if (Build.VERSION.SDK_INT >= 14) {
            Calendar beginTime = Calendar.getInstance();
            Calendar endTime = Calendar.getInstance();
            try {
                JSONObject propertiesJSON = new JSONObject(properties);
                JSONObject start = propertiesJSON.getJSONObject("start");
                JSONObject end = propertiesJSON.optJSONObject("end");
                if (end == null) {
                    end = start;
                }
                description = propertiesJSON.getString("description");
                location = propertiesJSON.optString("location");
                summary = propertiesJSON.optString("summary");
                status = propertiesJSON.optString("status");
                beginTime.set(start.getInt("year"), start.getInt("month"), start.getInt("day"), start.getInt("hour"), start.getInt("min"));
                endTime.set(end.getInt("year"), end.getInt("month"), end.getInt("day"), end.getInt("hour"), end.getInt("min"));
            } catch (JSONException e) {
                e.printStackTrace();
            }
            Intent intent = new Intent("android.intent.action.INSERT").setData(CalendarContract.Events.CONTENT_URI).putExtra("beginTime", beginTime.getTimeInMillis()).putExtra("endTime", endTime.getTimeInMillis()).putExtra("title", summary).putExtra("description", description).putExtra("eventLocation", location).putExtra("eventStatus", status);
            this.mMraidView.getContext().startActivity(intent);
        }
    }

    @JavascriptInterface
    public void createEvent(final String date, final String title, final String body) {
        Cursor cursor;
        TapjoyLog.d(TAG, "createEvent: date: " + date + " title: " + title + " body: " + body);
        ContentResolver cr = this.mContext.getContentResolver();
        String[] cols = {"_id", "displayName", "_sync_account"};
        if (Integer.parseInt(Build.VERSION.SDK) == 8) {
            cursor = cr.query(Uri.parse("content://com.android.calendar/calendars"), cols, null, null, null);
        } else {
            cursor = cr.query(Uri.parse("content://calendar/calendars"), cols, null, null, null);
        }
        if (cursor == null || (cursor != null && !cursor.moveToFirst())) {
            Toast.makeText(this.mContext, "No calendar account found", 1).show();
            if (cursor != null) {
                cursor.close();
                return;
            }
            return;
        }
        if (cursor.getCount() == 1) {
            addCalendarEvent(cursor.getInt(0), date, title, body);
        } else {
            final List<Map<String, String>> entries = new ArrayList<>();
            for (int i = 0; i < cursor.getCount(); i++) {
                Map<String, String> entry = new HashMap<>();
                entry.put("ID", cursor.getString(0));
                entry.put("NAME", cursor.getString(1));
                entry.put("EMAILID", cursor.getString(2));
                entries.add(entry);
                cursor.moveToNext();
            }
            AlertDialog.Builder builder = new AlertDialog.Builder(this.mContext);
            builder.setTitle("Choose Calendar to save event to");
            ListAdapter adapter = new SimpleAdapter(this.mContext, entries, R.layout.two_line_list_item, new String[]{"NAME", "EMAILID"}, new int[]{R.id.text1, R.id.text2});
            builder.setSingleChoiceItems(adapter, -1, new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface dialog, int which) {
                    Map<String, String> entry2 = (Map) entries.get(which);
                    Utility.this.addCalendarEvent(Integer.parseInt(entry2.get("ID")), date, title, body);
                    dialog.cancel();
                }
            });
            builder.create().show();
        }
        cursor.close();
    }

    private void addCalendarEvent(int callId, String date, String title, String body) {
        Uri newEvent;
        ContentResolver cr = this.mContext.getContentResolver();
        long dtStart = Long.parseLong(date);
        long dtEnd = dtStart + 3600000;
        ContentValues cv = new ContentValues();
        cv.put("calendar_id", Integer.valueOf(callId));
        cv.put("title", title);
        cv.put("description", body);
        cv.put("dtstart", Long.valueOf(dtStart));
        cv.put("hasAlarm", (Integer) 1);
        cv.put("dtend", Long.valueOf(dtEnd));
        if (Integer.parseInt(Build.VERSION.SDK) == 8) {
            newEvent = cr.insert(Uri.parse("content://com.android.calendar/events"), cv);
        } else {
            newEvent = cr.insert(Uri.parse("content://calendar/events"), cv);
        }
        if (newEvent != null) {
            long id = Long.parseLong(newEvent.getLastPathSegment());
            ContentValues values = new ContentValues();
            values.put("event_id", Long.valueOf(id));
            values.put(TJAdUnitConstants.String.METHOD, (Integer) 1);
            values.put("minutes", (Integer) 15);
            if (Integer.parseInt(Build.VERSION.SDK) == 8) {
                cr.insert(Uri.parse("content://com.android.calendar/reminders"), values);
            } else {
                cr.insert(Uri.parse("content://calendar/reminders"), values);
            }
        }
        Toast.makeText(this.mContext, "Event added to calendar", 0).show();
    }

    public String copyTextFromJarIntoAssetDir(String alias, String source) {
        return this.mAssetController.copyTextFromJarIntoAssetDir(alias, source);
    }

    public String copyTextFromJarIntoString(String source) {
        return this.mAssetController.copyTextFromJarIntoString(source);
    }

    public void setMaxSize(int w, int h) {
        this.mDisplayController.setMaxSize(w, h);
    }

    public String writeToDiskWrap(InputStream is, String currentFile, boolean storeInHashedDirectory, String injection, String bridgePath) throws IllegalStateException, IOException {
        return this.mAssetController.writeToDiskWrap(is, currentFile, storeInHashedDirectory, injection, bridgePath);
    }

    @JavascriptInterface
    public void activate(String event) {
        TapjoyLog.d(TAG, "activate: " + event);
        if (event.equalsIgnoreCase(Defines.Events.NETWORK_CHANGE)) {
            this.mNetworkController.startNetworkListener();
            return;
        }
        if (this.mLocationController.allowLocationServices() && event.equalsIgnoreCase(Defines.Events.LOCATION_CHANGE)) {
            this.mLocationController.startLocationListener();
            return;
        }
        if (event.equalsIgnoreCase(Defines.Events.SHAKE)) {
            this.mSensorController.startShakeListener();
            return;
        }
        if (event.equalsIgnoreCase(Defines.Events.TILT_CHANGE)) {
            this.mSensorController.startTiltListener();
        } else if (event.equalsIgnoreCase(Defines.Events.HEADING_CHANGE)) {
            this.mSensorController.startHeadingListener();
        } else if (event.equalsIgnoreCase(Defines.Events.ORIENTATION_CHANGE)) {
            this.mDisplayController.startConfigurationListener();
        }
    }

    @JavascriptInterface
    public void deactivate(String event) {
        TapjoyLog.d(TAG, "deactivate: " + event);
        if (event.equalsIgnoreCase(Defines.Events.NETWORK_CHANGE)) {
            this.mNetworkController.stopNetworkListener();
            return;
        }
        if (event.equalsIgnoreCase(Defines.Events.LOCATION_CHANGE)) {
            this.mLocationController.stopAllListeners();
            return;
        }
        if (event.equalsIgnoreCase(Defines.Events.SHAKE)) {
            this.mSensorController.stopShakeListener();
            return;
        }
        if (event.equalsIgnoreCase(Defines.Events.TILT_CHANGE)) {
            this.mSensorController.stopTiltListener();
        } else if (event.equalsIgnoreCase(Defines.Events.HEADING_CHANGE)) {
            this.mSensorController.stopHeadingListener();
        } else if (event.equalsIgnoreCase(Defines.Events.ORIENTATION_CHANGE)) {
            this.mDisplayController.stopConfigurationListener();
        }
    }

    public void deleteOldAds() {
        this.mAssetController.deleteOldAds();
    }

    @Override
    public void stopAllListeners() {
        try {
            this.mAssetController.stopAllListeners();
            this.mDisplayController.stopAllListeners();
            this.mLocationController.stopAllListeners();
            this.mNetworkController.stopAllListeners();
            this.mSensorController.stopAllListeners();
        } catch (Exception e) {
        }
    }

    @JavascriptInterface
    public void showAlert(String message) {
        TapjoyLog.e(TAG, message);
    }
}
