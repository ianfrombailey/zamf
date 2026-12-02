package com.mobileapptracker;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;

public class Tracker extends BroadcastReceiver {
    SharedPreferences SP;

    @Override
    public void onReceive(Context context, Intent intent) {
        String referrer = intent.getStringExtra("referrer");
        if (referrer != null) {
            this.SP = context.getSharedPreferences("mat_referrer", 0);
            SharedPreferences.Editor editor = this.SP.edit();
            editor.putString("referrer", referrer);
            editor.commit();
        }
    }
}
