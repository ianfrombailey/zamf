package com.google.android.gms.auth;

import android.accounts.AccountManager;
import android.app.Notification;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.ComponentName;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.content.res.Resources;
import android.os.Bundle;
import android.os.Looper;
import android.os.RemoteException;
import android.text.TextUtils;
import android.util.Log;
import com.google.android.gms.R;
import com.google.android.gms.common.GooglePlayServicesUtil;
import com.google.android.gms.internal.a;
import com.google.android.gms.internal.a$a;
import com.google.android.gms.internal.h;
import java.io.IOException;
import java.net.URISyntaxException;

public final class GoogleAuthUtil {
    public static final String GOOGLE_ACCOUNT_TYPE = "com.google";
    public static final String KEY_HANDLE_NOTIFICATION = "handle_notification";
    public static final String KEY_REQUEST_VISIBLE_ACTIVITIES = "request_visible_actions";
    private static final ComponentName w = new ComponentName("com.google.android.gms", "com.google.android.gms.auth.GetToken");
    private static final ComponentName x = new ComponentName("com.google.android.gms", "com.google.android.gms.recovery.RecoveryService");
    private static final Intent y = new Intent().setComponent(w);
    private static final Intent z = new Intent().setComponent(x);

    private GoogleAuthUtil() {
    }

    private static String a(Context context, String str, String str2, Bundle bundle) throws IOException, GoogleAuthException {
        if (bundle == null) {
            bundle = new Bundle();
        }
        try {
            return getToken(context, str, str2, bundle);
        } catch (GooglePlayServicesAvailabilityException e) {
            PendingIntent errorPendingIntent = GooglePlayServicesUtil.getErrorPendingIntent(e.getConnectionStatusCode(), context, 0);
            Resources resources = context.getResources();
            Notification notification = new Notification(17301642, resources.getString(R.string.auth_client_play_services_err_notification_msg), System.currentTimeMillis());
            notification.flags |= 16;
            String packageName = context.getApplicationInfo().name;
            if (TextUtils.isEmpty(packageName)) {
                packageName = context.getPackageName();
            }
            notification.setLatestEventInfo(context, resources.getString(R.string.auth_client_availability_notification_title), resources.getString(R.string.auth_client_requested_by_msg, packageName), errorPendingIntent);
            ((NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE)).notify(39789, notification);
            throw new UserRecoverableNotifiedException("User intervention required. Notification has been pushed.");
        } catch (UserRecoverableAuthException e2) {
            throw new UserRecoverableNotifiedException("User intervention required. Notification has been pushed.");
        }
    }

    private static void a(Context context) throws GoogleAuthException {
        int iIsGooglePlayServicesAvailable = GooglePlayServicesUtil.isGooglePlayServicesAvailable(context);
        if (iIsGooglePlayServicesAvailable != 0) {
            Intent intentA = GooglePlayServicesUtil.a(context, iIsGooglePlayServicesAvailable, -1);
            String str = "GooglePlayServices not available due to error " + iIsGooglePlayServicesAvailable;
            Log.e("GoogleAuthUtil", str);
            if (intentA != null) {
                throw new GooglePlayServicesAvailabilityException(iIsGooglePlayServicesAvailable, "GooglePlayServicesNotAvailable", intentA);
            }
            throw new GoogleAuthException(str);
        }
    }

    private static void a(Intent intent) {
        if (intent == null) {
            throw new IllegalArgumentException("Callack cannot be null.");
        }
        try {
            Intent.parseUri(intent.toUri(1), 1);
        } catch (URISyntaxException e) {
            throw new IllegalArgumentException("Parameter callback contains invalid data. It must be serializable using toUri() and parseUri().");
        }
    }

    private static boolean a(String str) {
        return "NetworkError".equals(str) || "ServiceUnavailable".equals(str) || "Timeout".equals(str);
    }

    private static void b(Context context) {
        Looper looperMyLooper = Looper.myLooper();
        if (looperMyLooper == null || looperMyLooper != context.getMainLooper()) {
            return;
        }
        IllegalStateException illegalStateException = new IllegalStateException("calling this from your main thread can lead to deadlock");
        Log.e("GoogleAuthUtil", "Calling this from your main thread can lead to deadlock and/or ANRs", illegalStateException);
        throw illegalStateException;
    }

    private static boolean b(String str) {
        return "BadAuthentication".equals(str) || "CaptchaRequired".equals(str) || "DeviceManagementRequiredOrSyncDisabled".equals(str) || "NeedPermission".equals(str) || "NeedsBrowser".equals(str) || "UserCancel".equals(str) || "AppDownloadRequired".equals(str);
    }

    public static String getToken(Context context, String accountName, String scope) throws IOException, GoogleAuthException {
        return getToken(context, accountName, scope, new Bundle());
    }

    public static String getToken(Context context, String accountName, String scope, Bundle extras) throws GoogleAuthException, IOException {
        Context applicationContext = context.getApplicationContext();
        b(applicationContext);
        a(applicationContext);
        Bundle extras2 = extras == null ? new Bundle() : new Bundle(extras);
        if (!extras2.containsKey("androidPackageName")) {
            extras2.putString("androidPackageName", context.getPackageName());
        }
        h hVar = new h();
        try {
            if (!context.bindService(y, hVar, 1)) {
                throw new UserRecoverableAuthException("AppDownloadRequired", null);
            }
            try {
                Bundle bundleA = a$a.a(hVar.d()).a(accountName, scope, extras2);
                String string = bundleA.getString("authtoken");
                if (!TextUtils.isEmpty(string)) {
                    context.unbindService(hVar);
                    return string;
                }
                String string2 = bundleA.getString("Error");
                Intent intent = (Intent) bundleA.getParcelable("userRecoveryIntent");
                if (b(string2)) {
                    throw new UserRecoverableAuthException(string2, intent);
                }
                if (a(string2)) {
                    throw new IOException(string2);
                }
                throw new GoogleAuthException(string2);
            } catch (RemoteException e) {
                Log.i("GoogleAuthUtil", "GMS remote exception ", e);
                throw new IOException("remote exception");
            } catch (InterruptedException e2) {
                throw new GoogleAuthException("Interrupted");
            }
        } catch (Throwable th) {
            context.unbindService(hVar);
            throw th;
        }
    }

    public static String getTokenWithNotification(Context context, String accountName, String scope, Bundle extras) throws IOException, GoogleAuthException {
        if (extras == null) {
            extras = new Bundle();
        }
        extras.putBoolean("handle_notification", true);
        return a(context, accountName, scope, extras);
    }

    public static String getTokenWithNotification(Context context, String accountName, String scope, Bundle extras, Intent callback) throws IOException, GoogleAuthException {
        a(callback);
        if (extras == null) {
            extras = new Bundle();
        }
        extras.putParcelable("callback_intent", callback);
        extras.putBoolean("handle_notification", true);
        return a(context, accountName, scope, extras);
    }

    public static String getTokenWithNotification(Context context, String accountName, String scope, Bundle extras, String authority, Bundle syncBundle) throws IOException, GoogleAuthException {
        if (TextUtils.isEmpty(authority)) {
            throw new IllegalArgumentException("Authority cannot be empty or null.");
        }
        if (extras == null) {
            extras = new Bundle();
        }
        if (syncBundle == null) {
            syncBundle = new Bundle();
        }
        ContentResolver.validateSyncExtrasBundle(syncBundle);
        extras.putString("authority", authority);
        extras.putBundle("sync_extras", syncBundle);
        extras.putBoolean("handle_notification", true);
        return a(context, accountName, scope, extras);
    }

    public static void invalidateToken(Context context, String token) {
        AccountManager.get(context).invalidateAuthToken("com.google", token);
    }
}
