package com.flurry.android;

import android.view.Window;

final class x {
    x() {
    }

    public static void a(Window window) {
        if (window != null && l.SDK_INT >= 11) {
            window.setFlags(16777216, 16777216);
        }
    }
}
