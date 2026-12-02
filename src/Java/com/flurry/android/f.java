package com.flurry.android;

import android.widget.VideoView;

final class f {
    private FlurryFullscreenTakeoverActivity h;

    f(FlurryFullscreenTakeoverActivity flurryFullscreenTakeoverActivity) {
        this(flurryFullscreenTakeoverActivity, (byte) 0);
    }

    private f(FlurryFullscreenTakeoverActivity flurryFullscreenTakeoverActivity, byte b) {
        this.h = flurryFullscreenTakeoverActivity;
    }

    public final boolean a(String str, boolean z) {
        if (!FlurryFullscreenTakeoverActivity.c(str)) {
            return false;
        }
        FlurryFullscreenTakeoverActivity.a(this.h, new VideoView(this.h));
        FlurryFullscreenTakeoverActivity.a(this.h).setFocusable(true);
        FlurryFullscreenTakeoverActivity.a(this.h).setFocusableInTouchMode(true);
        FlurryFullscreenTakeoverActivity.a(this.h, z);
        FlurryFullscreenTakeoverActivity.a(this.h, str);
        return true;
    }
}
