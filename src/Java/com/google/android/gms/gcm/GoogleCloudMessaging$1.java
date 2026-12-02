package com.google.android.gms.gcm;

import android.content.Intent;
import android.os.Handler;
import android.os.Looper;
import android.os.Message;

// anonymous class of GoogleCloudMessaging, written out because proguard renamed its fields.
class GoogleCloudMessaging$1 extends Handler {
    final GoogleCloudMessaging el;

    GoogleCloudMessaging$1(GoogleCloudMessaging el, Looper looper) {
        super(looper);
        this.el = el;
    }

    @Override
    public void handleMessage(Message msg) {
        this.el.ei.add((Intent) msg.obj);
    }
}
