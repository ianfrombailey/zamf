package com.mobileapptracker;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;

public class FacebookReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        SharedPreferences SP = context.getSharedPreferences("mat_fb_intent", 0);
        SharedPreferences.Editor editor = SP.edit();
        editor.putString("action", intent.getAction());
        editor.commit();
    }
}
