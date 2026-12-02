package com.glu.plugins.AUnityInstaller;

import android.app.Activity;

public interface ActivityLifetimeListener {
    void onPause(Activity activity);

    void onRestart(Activity activity);

    void onResume(Activity activity);

    void onStart(Activity activity);

    void onStop(Activity activity);
}
