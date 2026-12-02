package com.flurry.android;

import android.content.Context;
import android.widget.VideoView;

final class ce extends VideoView {
    public ce(Context context) {
        super(context);
        setFocusable(true);
        setFocusableInTouchMode(true);
    }

    @Override
    public final void seekTo(int i) {
        if (i < getCurrentPosition()) {
            super.seekTo(i);
        }
    }
}
