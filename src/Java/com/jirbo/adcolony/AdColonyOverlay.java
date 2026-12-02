package com.jirbo.adcolony;

import android.content.res.Configuration;
import android.graphics.drawable.ColorDrawable;
import android.view.Display;
import android.widget.FrameLayout;

public class AdColonyOverlay extends AdColonyVideo {
    @Override
    public void onConfigurationChanged(Configuration new_config) {
        try {
            super.onConfigurationChanged(new_config);
            if (this.video_view != null) {
                Display display = getWindowManager().getDefaultDisplay();
                int w = display.getWidth();
                int h = display.getHeight();
                if (w != this.display_width || h != this.display_height) {
                    this.display_width = w;
                    this.display_height = h;
                    if (AdColony.is_tablet) {
                        if (w > h) {
                            getWindow().setBackgroundDrawable(new ColorDrawable(-16777216));
                            h = (int) (((double) h) * 0.9d);
                        } else {
                            getWindow().setBackgroundDrawable(new ColorDrawable(Integer.MIN_VALUE));
                        }
                    }
                    video_seek_to_ms = this.video_view.getCurrentPosition();
                    this.layout.removeAllViews();
                    this.layout.addView(this.video_view, new FrameLayout.LayoutParams(w, h, 17));
                    this.layout.addView(this.video_overlay, new FrameLayout.LayoutParams(w, h, 17));
                    if (!video_finished) {
                        this.video_view.requestFocus();
                        this.video_view.seekTo(video_seek_to_ms);
                        if (!AdColonyVideoDialog.skip_dialog) {
                            this.video_view.start();
                        }
                    }
                }
            }
        } catch (RuntimeException e) {
        }
    }
}
