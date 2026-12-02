package com.jirbo.adcolony;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.view.Display;
import android.view.KeyEvent;
import android.view.MotionEvent;

public class AdColonyVideoDialog {
    static AdColonyVideoDialog current;
    static AdColonyImage img_bg;
    static AdColonyImage img_cancel;
    static AdColonyImage img_confirm;
    static AdColonyImage img_logo;
    static double scale;
    int button_x1;
    int button_x2;
    int button_y;
    int center_x;
    int center_y;
    int dialog_type;
    int left_x;
    long start_ms = System.currentTimeMillis();
    int top_y;
    AdColonyVideo video;
    public static int cancel_v4vc = 1;
    static Rect bounds = new Rect();
    static Paint text_paint = new Paint(1);
    static float[] widths = new float[80];
    static boolean skip_dialog = false;

    public static boolean isReady() {
        if (img_bg != null) {
            return true;
        }
        AdManager.ResourceGroup resources = AdColony.adManager().resources;
        if (!resources.isReady("v4vc-alert-bg@2x") || !resources.isReady("v4vc-alert-logo@2x") || !resources.isReady("v4vc-btn-confirm@2x") || !resources.isReady("v4vc-btn-cancel@2x")) {
            return false;
        }
        img_bg = new AdColonyImage(resources.get("v4vc-alert-bg@2x").filepath());
        img_logo = new AdColonyImage(resources.get("v4vc-alert-logo@2x").filepath());
        img_confirm = new AdColonyImage(resources.get("v4vc-btn-confirm@2x").filepath());
        img_cancel = new AdColonyImage(resources.get("v4vc-btn-cancel@2x").filepath());
        Display display = AdColony.activity().getWindowManager().getDefaultDisplay();
        int w = display.getWidth();
        int h = display.getHeight();
        if (w > 480) {
            w = 480;
        }
        if (h > 480) {
            h = 480;
        }
        double scale2 = w < h ? ((double) w) / 320.0d : ((double) h) / 320.0d;
        scale = scale2;
        img_bg.resize(scale2 / 2.0d);
        img_logo.resize(scale2 / 2.0d);
        img_confirm.resize(scale2 / 2.0d);
        img_cancel.resize(scale2 / 2.0d);
        text_paint.setTextSize((float) (16.0d * scale2));
        text_paint.setFakeBoldText(true);
        return true;
    }

    public AdColonyVideoDialog(int dialog_type, AdColonyVideo video) {
        this.dialog_type = dialog_type;
        this.video = video;
        if (isReady()) {
            current = this;
        }
    }

    int textWidthOf(String text) {
        text_paint.getTextWidths(text, widths);
        float w = 0.0f;
        int count = text.length();
        for (int i = 0; i < count; i++) {
            w += widths[i];
        }
        return (int) w;
    }

    int fontHeight() {
        return (int) text_paint.getTextSize();
    }

    void drawEmbossedText(String text, int x, int y, Canvas canvas) {
        int w = textWidthOf(text);
        int x2 = x - (w / 2);
        text_paint.setColor(-986896);
        canvas.drawText(text, x2 + 1, y + 1, text_paint);
        text_paint.setColor(-8355712);
        canvas.drawText(text, x2, y, text_paint);
    }

    void drawShadowText(String text, int x, int y, Canvas canvas) {
        int w = textWidthOf(text);
        int x2 = x - (w / 2);
        text_paint.setColor(-8355712);
        canvas.drawText(text, x2 + 2, y + 2, text_paint);
        text_paint.setColor(-1);
        canvas.drawText(text, x2, y, text_paint);
    }

    void drawButtonText(String text, int x1, int y1, Canvas canvas) {
        drawShadowText(text, x1 + (img_confirm.width / 2), y1 + (img_confirm.height / 2) + ((fontHeight() * 4) / 10), canvas);
    }

    boolean buttonContains(int x, int y, int button_x1, int button_y1) {
        return x >= button_x1 && y >= button_y1 && x < img_confirm.width + button_x1 && y < img_confirm.height + button_y1;
    }

    void onDraw(Canvas canvas) {
        if (this.video.video_view != null) {
            calculatePosition();
            long cur_ms = System.currentTimeMillis();
            int elapsed_ms = (int) (cur_ms - this.start_ms);
            int alpha = (elapsed_ms * 255) / 1000;
            if (alpha > 128) {
                alpha = 128;
            }
            canvas.drawARGB(alpha, 0, 0, 0);
            img_bg.draw(canvas, this.left_x, this.top_y);
            int h = fontHeight();
            int vspace = (h * 3) / 2;
            if (this.dialog_type == cancel_v4vc) {
                drawEmbossedText("Completion is required to receive", this.center_x, this.center_y - (vspace * 2), canvas);
                drawEmbossedText("your reward.", this.center_x, this.center_y - vspace, canvas);
                drawEmbossedText("Are you sure you want to skip?", this.center_x, this.center_y, canvas);
                skip_dialog = true;
                img_confirm.draw(canvas, this.button_x1, this.button_y);
                img_cancel.draw(canvas, this.button_x2, this.button_y);
                drawButtonText("Yes", this.button_x1, this.button_y, canvas);
                drawButtonText("No", this.button_x2, this.button_y, canvas);
            }
        }
    }

    void calculatePosition() {
        this.video.video_view.getDrawingRect(bounds);
        int w = bounds.width();
        int h = bounds.height();
        this.left_x = (w - img_bg.width) / 2;
        this.top_y = (h - img_bg.height) / 2;
        this.center_x = this.left_x + (img_bg.width / 2);
        this.center_y = this.top_y + (img_bg.height / 2);
        this.button_y = this.top_y + ((int) (((double) img_bg.height) - (((double) img_confirm.height) + (scale * 16.0d))));
        if (this.dialog_type == cancel_v4vc) {
            this.button_x1 = this.left_x + ((int) (scale * 16.0d));
            this.button_x2 = this.left_x + ((int) (((double) img_bg.width) - (((double) img_confirm.width) + (scale * 16.0d))));
        } else {
            this.button_x1 = this.center_x - (img_confirm.width / 2);
        }
    }

    public boolean onKeyDown(int keycode, KeyEvent event) {
        if (this.video.video_view == null || keycode != 4) {
            return false;
        }
        current = null;
        this.video.video_view.start();
        return true;
    }

    public boolean onTouchEvent(MotionEvent event) {
        if (this.video.video_view == null || event.getAction() != 0) {
            return false;
        }
        int x = (int) event.getX();
        int y = (int) event.getY();
        if (this.dialog_type != cancel_v4vc) {
            return false;
        }
        if (buttonContains(x, y, this.button_x1, this.button_y)) {
            current = null;
            AdColonyVideo adColonyVideo = this.video;
            AdManager.VideoZoneInfo videoZoneInfo = AdColonyVideo.video_ad.zone_info;
            AdColonyVideo adColonyVideo2 = this.video;
            videoZoneInfo.setCurPlays(AdColonyVideo.video_ad.zone_info.getCurPlays() - 1);
            AdColonyVideo adColonyVideo3 = this.video;
            AdColonyVideo.active = false;
            this.video.finish();
            AdColonyVideo adColonyVideo4 = this.video;
            AdColonyVideo.video_ad.onFinished(false);
            skip_dialog = false;
            return true;
        }
        if (!buttonContains(x, y, this.button_x2, this.button_y)) {
            return false;
        }
        current = null;
        this.video.video_view.start();
        skip_dialog = false;
        return true;
    }
}
