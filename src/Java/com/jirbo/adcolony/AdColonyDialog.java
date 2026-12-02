package com.jirbo.adcolony;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.view.Display;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;

public class AdColonyDialog extends View {
    static AdColonyDialog current;
    static AdColonyImage img_bg;
    static AdColonyImage img_cancel;
    static AdColonyImage img_confirm;
    static AdColonyImage img_logo;
    static double scale;
    AdColonyVideoAd ad;
    String amount;
    int button_x1;
    int button_x2;
    int button_y;
    int center_x;
    int center_y;
    int dialog_type;
    int left_x;
    long start_ms;
    int top_y;
    public static int pre_popup = 1;
    public static int post_popup = 2;
    public static int maxed_out = 3;
    static String amount_line_1 = "";
    static String amount_line_2 = "";
    static boolean one_line = true;
    static Paint text_paint = new Paint(1);
    static float[] widths = new float[80];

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

    public AdColonyDialog(String amount, int dialog_type, AdColonyVideoAd ad) {
        super(AdColony.activity());
        this.start_ms = System.currentTimeMillis();
        this.amount = amount;
        this.dialog_type = dialog_type;
        this.ad = ad;
        if (isReady()) {
            AdColony.activity().addContentView(this, new FrameLayout.LayoutParams(-1, -1, 17));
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

    @Override
    public void onDraw(Canvas canvas) {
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
        if (this.dialog_type == post_popup) {
            splitLine(this.amount, "You earned ");
            if (one_line) {
                drawEmbossedText("Thanks for watching", this.center_x, this.center_y - (vspace * 2), canvas);
                drawEmbossedText("the sponsored video.", this.center_x, this.center_y - vspace, canvas);
                drawEmbossedText("You earned " + amount_line_1, this.center_x, this.center_y, canvas);
            } else {
                drawEmbossedText("Thanks for watching", this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 2.5d)), canvas);
                drawEmbossedText("the sponsored video.", this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 1.5d)), canvas);
                drawEmbossedText("You earned " + amount_line_1, this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 0.5d)), canvas);
                drawEmbossedText(amount_line_2, this.center_x, (int) (((double) this.center_y) - (((double) vspace) * (-0.5d))), canvas);
            }
            img_confirm.draw(canvas, this.button_x1, this.button_y);
            drawButtonText("Ok", this.button_x1, this.button_y, canvas);
        } else if (this.dialog_type == maxed_out) {
            drawEmbossedText("You've reached your daily reward", this.center_x, this.center_y - (vspace * 2), canvas);
            drawEmbossedText("cap.  Please check back tomorrow", this.center_x, this.center_y - vspace, canvas);
            drawEmbossedText("for more video rewards.  Thanks!", this.center_x, this.center_y, canvas);
            img_confirm.draw(canvas, this.button_x1, this.button_y);
            drawButtonText("Ok", this.button_x1, this.button_y, canvas);
        } else {
            splitLine(this.amount, "");
            if (!one_line) {
                drawEmbossedText("Watch a video to earn", this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 2.8d)), canvas);
                drawEmbossedText(amount_line_1, this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 2.05d)), canvas);
                drawEmbossedText(amount_line_2, this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 1.3d)), canvas);
            } else {
                drawEmbossedText("Watch a video to earn", this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 2.5d)), canvas);
                drawEmbossedText(amount_line_1, this.center_x, (int) (((double) this.center_y) - (((double) vspace) * 1.5d)), canvas);
            }
            img_logo.draw(canvas, this.center_x - (img_logo.width / 2), this.center_y - (img_logo.height / 2));
            img_confirm.draw(canvas, this.button_x1, this.button_y);
            img_cancel.draw(canvas, this.button_x2, this.button_y);
            drawButtonText("Yes", this.button_x1, this.button_y, canvas);
            drawButtonText("No", this.button_x2, this.button_y, canvas);
        }
        if (alpha != 128) {
            invalidate();
        }
    }

    void splitLine(String st, String extra) {
        int text_width = textWidthOf(st);
        amount_line_1 = "";
        amount_line_2 = "";
        String temp_amount = "";
        if (text_width > (img_bg.width - textWidthOf("WW")) - textWidthOf(extra)) {
            int space = 0;
            int index = 0;
            one_line = false;
            int i = 0;
            while (i < (img_bg.width - textWidthOf("WW")) - textWidthOf(extra)) {
                temp_amount = temp_amount + st.charAt(index);
                index++;
                i = textWidthOf(temp_amount);
            }
            for (int i2 = 0; i2 < index; i2++) {
                if (temp_amount.charAt(i2) == ' ' && i2 >= 3) {
                    space = i2;
                    amount_line_1 = st.substring(0, space);
                } else {
                    amount_line_1 = space < 3 ? st.substring(0, index) : amount_line_1;
                }
            }
            amount_line_2 = space < 3 ? st.substring(index) : st.substring(space);
            return;
        }
        one_line = true;
        amount_line_1 = st;
        amount_line_2 = "";
    }

    void calculatePosition() {
        Display display = AdColony.activity().getWindowManager().getDefaultDisplay();
        int w = display.getWidth();
        int h = display.getHeight();
        this.left_x = (w - img_bg.width) / 2;
        this.top_y = ((h - img_bg.height) / 2) - 80;
        this.center_x = this.left_x + (img_bg.width / 2);
        this.center_y = this.top_y + (img_bg.height / 2);
        this.button_y = this.top_y + ((int) (((double) img_bg.height) - (((double) img_confirm.height) + (scale * 16.0d))));
        if (this.dialog_type == pre_popup) {
            this.button_x1 = this.left_x + ((int) (scale * 16.0d));
            this.button_x2 = this.left_x + ((int) (((double) img_bg.width) - (((double) img_confirm.width) + (scale * 16.0d))));
        } else {
            this.button_x1 = this.center_x - (img_confirm.width / 2);
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        if (event.getAction() == 0) {
            int x = (int) event.getX();
            int y = (int) event.getY();
            if (this.dialog_type == post_popup) {
                if (buttonContains(x, y, this.button_x1, this.button_y)) {
                    current = null;
                    ((ViewGroup) getParent()).removeView(this);
                    if (this.ad.listener != null) {
                        this.ad.listener.onAdColonyVideoFinished();
                        return true;
                    }
                    return true;
                }
                return true;
            }
            if (this.dialog_type == maxed_out) {
                if (buttonContains(x, y, this.button_x1, this.button_y)) {
                    current = null;
                    ((ViewGroup) getParent()).removeView(this);
                    return true;
                }
                return true;
            }
            if (buttonContains(x, y, this.button_x1, this.button_y)) {
                current = null;
                ((ViewGroup) getParent()).removeView(this);
                this.ad.showV4VC(this.ad.listener, AdColony.vc_post_popup);
                return true;
            }
            if (buttonContains(x, y, this.button_x2, this.button_y)) {
                current = null;
                ((ViewGroup) getParent()).removeView(this);
                return true;
            }
            return true;
        }
        return true;
    }
}
