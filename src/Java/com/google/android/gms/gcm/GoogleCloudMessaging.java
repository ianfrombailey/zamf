package com.google.android.gms.gcm;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Messenger;
import java.io.IOException;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;

public class GoogleCloudMessaging {
    public static final String ERROR_MAIN_THREAD = "MAIN_THREAD";
    public static final String ERROR_SERVICE_NOT_AVAILABLE = "SERVICE_NOT_AVAILABLE";
    public static final String MESSAGE_TYPE_DELETED = "deleted_messages";
    public static final String MESSAGE_TYPE_MESSAGE = "gcm";
    public static final String MESSAGE_TYPE_SEND_ERROR = "send_error";
    static GoogleCloudMessaging ef;
    private Context eg;
    private PendingIntent eh;
    final BlockingQueue<Intent> ei = new LinkedBlockingQueue();
    private Handler ej = new GoogleCloudMessaging$1(this, Looper.getMainLooper());
    private Messenger ek = new Messenger(this.ej);

    private void aw() {
        Intent intent = new Intent("com.google.android.c2dm.intent.UNREGISTER");
        intent.setPackage("com.google.android.gms");
        this.ei.clear();
        intent.putExtra("google.messenger", this.ek);
        b(intent);
        this.eg.startService(intent);
    }

    private void b(String... strArr) {
        String strC = c(strArr);
        Intent intent = new Intent("com.google.android.c2dm.intent.REGISTER");
        intent.setPackage("com.google.android.gms");
        intent.putExtra("google.messenger", this.ek);
        b(intent);
        intent.putExtra("sender", strC);
        this.eg.startService(intent);
    }

    public static synchronized GoogleCloudMessaging getInstance(Context context) {
        if (ef == null) {
            ef = new GoogleCloudMessaging();
            ef.eg = context;
        }
        return ef;
    }

    synchronized void ax() {
        if (this.eh != null) {
            this.eh.cancel();
            this.eh = null;
        }
    }

    synchronized void b(Intent intent) {
        if (this.eh == null) {
            this.eh = PendingIntent.getBroadcast(this.eg, 0, new Intent(), 0);
        }
        intent.putExtra("app", this.eh);
    }

    String c(String... strArr) {
        if (strArr == null || strArr.length == 0) {
            throw new IllegalArgumentException("No senderIds");
        }
        StringBuilder sb = new StringBuilder(strArr[0]);
        for (int i = 1; i < strArr.length; i++) {
            sb.append(',').append(strArr[i]);
        }
        return sb.toString();
    }

    public void close() {
        ax();
    }

    public String getMessageType(Intent intent) {
        if (!"com.google.android.c2dm.intent.RECEIVE".equals(intent.getAction())) {
            return null;
        }
        String stringExtra = intent.getStringExtra("message_type");
        return stringExtra == null ? "gcm" : stringExtra;
    }

    public String register(String... senderIds) throws IOException {
        if (Looper.getMainLooper() == Looper.myLooper()) {
            throw new IOException("MAIN_THREAD");
        }
        this.ei.clear();
        b(senderIds);
        try {
            Intent intentPoll = this.ei.poll(5000L, TimeUnit.MILLISECONDS);
            if (intentPoll == null) {
                throw new IOException("SERVICE_NOT_AVAILABLE");
            }
            String stringExtra = intentPoll.getStringExtra("registration_id");
            if (stringExtra != null) {
                return stringExtra;
            }
            intentPoll.getStringExtra("error");
            String stringExtra2 = intentPoll.getStringExtra("error");
            if (stringExtra2 != null) {
                throw new IOException(stringExtra2);
            }
            throw new IOException("SERVICE_NOT_AVAILABLE");
        } catch (InterruptedException e) {
            throw new IOException(e.getMessage());
        }
    }

    public void send(String to, String msgId, long timeToLive, Bundle data) throws IOException {
        if (Looper.getMainLooper() == Looper.myLooper()) {
            throw new IOException("MAIN_THREAD");
        }
        if (to == null) {
            throw new IllegalArgumentException("Missing 'to'");
        }
        Intent intent = new Intent("com.google.android.gcm.intent.SEND");
        intent.putExtras(data);
        b(intent);
        intent.putExtra("google.to", to);
        intent.putExtra("google.message_id", msgId);
        intent.putExtra("google.ttl", Long.toString(timeToLive));
        this.eg.sendOrderedBroadcast(intent, null);
    }

    public void send(String to, String msgId, Bundle data) throws IOException {
        send(to, msgId, -1L, data);
    }

    public void unregister() throws IOException {
        if (Looper.getMainLooper() == Looper.myLooper()) {
            throw new IOException("MAIN_THREAD");
        }
        aw();
        try {
            Intent intentPoll = this.ei.poll(5000L, TimeUnit.MILLISECONDS);
            if (intentPoll == null) {
                throw new IOException("SERVICE_NOT_AVAILABLE");
            }
            if (intentPoll.getStringExtra("unregistered") != null) {
                return;
            }
            String stringExtra = intentPoll.getStringExtra("error");
            if (stringExtra == null) {
                throw new IOException("SERVICE_NOT_AVAILABLE");
            }
            throw new IOException(stringExtra);
        } catch (InterruptedException e) {
            throw new IOException(e.getMessage());
        }
    }
}
