package com.glu.plugins.AUnityInstaller;

import android.app.Activity;
import android.view.KeyEvent;

public interface ActivityKeyListener {
    boolean onKeyDown(Activity activity, int i, KeyEvent keyEvent);

    boolean onKeyUp(Activity activity, int i, KeyEvent keyEvent);
}
