package com.jirbo.adcolony;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.drawable.ColorDrawable;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;
import android.view.Display;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.widget.FrameLayout;
import java.io.FileInputStream;
import java.io.IOException;

public abstract class AdColonyVideo extends Activity {
    static boolean active;
    static boolean is_replay;
    static boolean unfocused;
    static AdColonyVideoAd video_ad;
    static boolean video_finished;
    static int video_height;
    static int video_seek_to_ms;
    static int video_width;
    static boolean visible;
    int display_height;
    int display_width;
    FileInputStream infile;
    FrameLayout layout;
    VideoOverlay video_overlay;
    CustomVideoView video_view;

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        active = true;
        requestWindowFeature(1);
        getWindow().setFlags(1024, 1024);
        if (AdColony.is_tablet) {
            Display display = getWindowManager().getDefaultDisplay();
            this.display_width = display.getWidth();
            this.display_height = display.getHeight();
            if (this.display_width > this.display_height) {
                getWindow().setBackgroundDrawable(new ColorDrawable(-16777216));
            } else {
                getWindow().setBackgroundDrawable(new ColorDrawable(Integer.MIN_VALUE));
            }
        } else {
            getWindow().setBackgroundDrawable(new ColorDrawable(-16777216));
            if (Build.VERSION.SDK_INT >= 10) {
                setRequestedOrientation(6);
            } else {
                setRequestedOrientation(0);
            }
        }
        Display display2 = getWindowManager().getDefaultDisplay();
        this.display_width = display2.getWidth();
        this.display_height = display2.getHeight();
        if (!AdColony.is_tablet && this.display_width < this.display_height) {
            int temp = this.display_width;
            this.display_width = this.display_height;
            this.display_height = temp;
        }
        setVolumeControlStream(3);
    }

    @Override
    public void onResume() {
        visible = true;
        super.onResume();
        this.layout = new FrameLayout(this);
        Display display = getWindowManager().getDefaultDisplay();
        this.display_width = display.getWidth();
        this.display_height = display.getHeight();
        int w = video_width;
        int h = video_height;
        if (w == 0) {
            w = this.display_width;
            h = this.display_height;
            if (AdColony.is_tablet && w > h) {
                h = (int) (((double) h) * 0.9d);
            }
        }
        this.video_view = new CustomVideoView(this);
        this.layout.addView(this.video_view, new FrameLayout.LayoutParams(w, h, 17));
        this.video_overlay = new VideoOverlay();
        this.layout.addView(this.video_overlay, new FrameLayout.LayoutParams(w, h, 17));
        setContentView(this.layout);
        this.video_view.setOnCompletionListener(this.video_overlay);
        this.video_view.setOnErrorListener(this.video_overlay);
        if (((video_height != this.display_height && video_width > this.display_width) || (video_height < this.display_height && video_width < this.display_width)) && video_width != 0 && AdColony.is_tablet) {
            float scale = ((float) this.display_height) / ((float) video_height) > ((float) this.display_width) / ((float) video_width) ? this.display_width / video_width : this.display_height / video_height;
            int scaled_w = (int) (video_width * scale);
            int scaled_h = (int) (video_width * scale);
            getWindow().setBackgroundDrawable(new ColorDrawable(Integer.MIN_VALUE));
            if (this.display_width > this.display_height) {
                scaled_h = (int) (((double) (video_width * scale)) * 0.9d);
                getWindow().setBackgroundDrawable(new ColorDrawable(-16777216));
            }
            this.video_overlay.setLayoutParams(new FrameLayout.LayoutParams(scaled_w, scaled_h, 17));
            this.video_view.setLayoutParams(new FrameLayout.LayoutParams(scaled_w, scaled_h, 17));
            this.video_overlay.request_adjustment = true;
        }
        if (AdManager.using_internal_storage) {
            try {
                this.infile = new FileInputStream(video_ad.video_info.video_filepath);
                this.video_view.setVideoPath(this.infile.getFD());
            } catch (IOException e) {
                AdColony.logError("Unable to play video: " + video_ad.video_info.video_filepath);
                video_ad.onFinished(false);
                active = false;
                finish();
                return;
            }
        } else {
            this.video_view.setVideoPath(video_ad.video_info.video_filepath);
        }
        if (!unfocused) {
            onWindowFocusChanged(true);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean has_focus) {
        if (has_focus) {
            unfocused = false;
            if (!video_finished && this.video_view != null) {
                this.video_view.requestFocus();
                this.video_view.seekTo(video_seek_to_ms);
                if (!AdColonyVideoDialog.skip_dialog) {
                    this.video_view.start();
                    return;
                }
                return;
            }
            return;
        }
        unfocused = true;
    }

    @Override
    public void onPause() {
        visible = false;
        if (this.video_view != null) {
            video_seek_to_ms = this.video_view.getCurrentPosition();
            this.video_view.stopPlayback();
            this.video_view = null;
        } else {
            video_seek_to_ms = 0;
        }
        super.onPause();
    }

    @Override
    public boolean onKeyDown(int keycode, KeyEvent event) {
        if (AdColonyVideoDialog.current != null && AdColonyVideoDialog.current.onKeyDown(keycode, event)) {
            return true;
        }
        if (keycode == 4) {
            if (!video_finished || this.video_overlay == null || this.video_overlay.selected_button != 0) {
                return true;
            }
            active = false;
            ReportingManager.logVideoContinueClick(video_ad);
            video_ad.onFinished(true);
            finish();
            return true;
        }
        return super.onKeyDown(keycode, event);
    }

    @Override
    public boolean onKeyUp(int keycode, KeyEvent event) {
        if (keycode == 4) {
            return true;
        }
        return super.onKeyUp(keycode, event);
    }

    class VideoOverlay extends View implements MediaPlayer.OnCompletionListener, MediaPlayer.OnErrorListener {
        long start_time_ms = System.currentTimeMillis() - ((long) AdColonyVideo.video_seek_to_ms);
        float bitmap_scale = 1.0f;
        boolean request_adjustment = true;
        int left_margin = 92;
        Paint paint = new Paint();
        Paint text_paint = new Paint(1);
        Matrix matrix = new Matrix();
        Rect bounds = new Rect();
        Matrix info_matrix = new Matrix();
        Matrix get_matrix = new Matrix();
        Matrix replay_matrix = new Matrix();
        Matrix continue_matrix = new Matrix();
        Bitmap[] original_normal_buttons = new Bitmap[4];
        Bitmap[] original_pressed_buttons = new Bitmap[4];
        Bitmap[] scaled_normal_buttons = new Bitmap[4];
        Bitmap[] scaled_pressed_buttons = new Bitmap[4];
        Matrix[] button_matrices = new Matrix[4];
        Handler on_button_press_handler = new Handler() {
            @Override
            public void handleMessage(Message m) {
                if (!AdColony.activity().isFinishing() && AdColonyVideo.this.video_view != null) {
                    VideoOverlay.this.onButton(m.what);
                }
            }
        };
        boolean error;
        Bitmap original_background;
        Bitmap scaled_background;
        int selected_button;
        int video_duration_ms;

        VideoOverlay() {
            super(AdColony.activity());
            this.original_background = BitmapFactory.decodeFile(AdColonyVideo.video_ad.video_info.image_filepath);
            if (this.original_background == null) {
                onError(null, 0, 0);
                this.error = true;
                return;
            }
            this.scaled_background = this.original_background;
            AdManager.ResourceGroup resources = AdColony.adManager().resources;
            this.original_normal_buttons[0] = resources.get("info-icon-normal").bitmap();
            this.original_normal_buttons[1] = resources.get("buy-icon-normal").bitmap();
            this.original_normal_buttons[2] = resources.get("replay-icon-normal").bitmap();
            this.original_normal_buttons[3] = resources.get("continue-icon-normal").bitmap();
            this.original_pressed_buttons[0] = resources.get("info-icon-pushed").bitmap();
            this.original_pressed_buttons[1] = resources.get("buy-icon-pushed").bitmap();
            this.original_pressed_buttons[2] = resources.get("replay-icon-pushed").bitmap();
            this.original_pressed_buttons[3] = resources.get("continue-icon-pushed").bitmap();
            for (int i = 0; i < 4; i++) {
                if (this.original_normal_buttons[i] == null || this.original_pressed_buttons[i] == null) {
                    onError(null, 0, 0);
                    this.error = true;
                    return;
                } else {
                    this.scaled_normal_buttons[i] = this.original_normal_buttons[i];
                    this.scaled_pressed_buttons[i] = this.original_pressed_buttons[i];
                    this.button_matrices[i] = new Matrix();
                }
            }
            if (AdColonyVideo.video_finished) {
                onAdColonyVideoFinished();
            }
            this.paint.setColor(-1);
            this.text_paint.setColor(-1056964609);
            this.bitmap_scale = AdColonyVideo.video_height / this.original_background.getWidth();
            this.text_paint.setTextSize(20.0f);
        }

        @Override
        public void onDraw(Canvas canvas) {
            if (!this.error) {
                adjustSize();
                if (AdColonyVideo.video_finished) {
                    canvas.drawARGB(255, 0, 0, 0);
                    canvas.drawBitmap(this.scaled_background, this.matrix, this.paint);
                    for (int i = 0; i < 4; i++) {
                        Bitmap img = this.scaled_normal_buttons[i];
                        if (i + 1 == this.selected_button) {
                            img = this.scaled_pressed_buttons[i];
                        }
                        canvas.drawBitmap(img, this.button_matrices[i], this.paint);
                    }
                    return;
                }
                if (AdColonyVideo.this.video_view != null) {
                    int elapsed_ms = AdColonyVideo.this.video_view.getCurrentPosition();
                    int ms_left = this.video_duration_ms - elapsed_ms;
                    int seconds_left = (ms_left + 999) / 1000;
                    if (elapsed_ms >= 500) {
                        int y = AdColonyVideo.video_height - 4;
                        if (AdColony.is_tablet) {
                            y -= 24;
                        }
                        if (seconds_left > 1) {
                            canvas.drawText("Your app will resume in " + seconds_left + " seconds", 16.0f, y, this.text_paint);
                        } else if (seconds_left == 1) {
                            canvas.drawText("Your app will resume in 1 second", 16.0f, y, this.text_paint);
                        }
                        if (AdColony.skippable) {
                            AdColonyVideo.this.video_view.getDrawingRect(this.bounds);
                            double icon_scale = ((double) this.bounds.height()) / 320.0d;
                            if (this.selected_button == 10) {
                                AdColonyVideo.video_ad.img_exit_pressed.draw(canvas, this.bounds.width() - AdColonyVideo.video_ad.img_exit_pressed.width, (int) (4.0d * icon_scale));
                            } else {
                                AdColonyVideo.video_ad.img_exit_normal.draw(canvas, this.bounds.width() - AdColonyVideo.video_ad.img_exit_normal.width, (int) (4.0d * icon_scale));
                            }
                        }
                    }
                    if (AdColonyVideoDialog.current != null) {
                        AdColonyVideoDialog.current.onDraw(canvas);
                    }
                }
                if (AdColonyVideo.visible) {
                    invalidate();
                }
            }
        }

        void onButton(int index) {
            switch (index) {
                case 1:
                    this.selected_button = 0;
                    ReportingManager.logVideoInfoClick(AdColonyVideo.video_ad);
                    String url = AdColonyVideo.video_ad.video_info.infoLink();
                    AdColonyBrowser.url = url;
                    if (AdColony.url_listener == null || AdColony.url_listener.handleAdColonyURL(url)) {
                    }
                    if (url.startsWith("market:") || url.startsWith("amzn:")) {
                        AdColonyVideo.this.startActivity(new Intent("android.intent.action.VIEW", Uri.parse(url)));
                    } else {
                        AdColonyVideo.this.startActivity(new Intent(AdColonyVideo.this, AdColonyBrowser.class));
                    }
                    break;
                case 2:
                    this.selected_button = 0;
                    ReportingManager.logVideoBuyClick(AdColonyVideo.video_ad);
                    String url2 = AdColonyVideo.video_ad.video_info.downloadLink();
                    AdColonyBrowser.url = url2;
                    if (AdColony.url_listener == null || !AdColony.url_listener.handleAdColonyURL(url2)) {
                        if (url2.startsWith("market:") || url2.startsWith("amzn:")) {
                            AdColonyVideo.this.startActivity(new Intent("android.intent.action.VIEW", Uri.parse(url2)));
                        } else {
                            AdColonyVideo.this.startActivity(new Intent(AdColonyVideo.this, AdColonyBrowser.class));
                        }
                    }
                    break;
                case 3:
                    ReportingManager.logVideoRequest(AdColonyVideo.video_ad);
                    ReportingManager.logVideoStart(AdColonyVideo.video_ad);
                    AdColonyVideo.is_replay = true;
                    AdColonyVideo.video_finished = false;
                    AdColonyVideo.this.video_view.requestFocus();
                    AdColonyVideo.video_seek_to_ms = 0;
                    AdColonyVideo.this.video_view.start();
                    this.selected_button = 0;
                    invalidate();
                    break;
                case 4:
                    AdColonyVideo.active = false;
                    AdColonyVideo.this.video_view.stopPlayback();
                    ReportingManager.logVideoContinueClick(AdColonyVideo.video_ad);
                    AdColonyVideo.this.finish();
                    AdColonyVideo.video_ad.onFinished(true);
                    break;
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                default:
                    this.selected_button = 0;
                    break;
                case 10:
                    this.selected_button = 0;
                    if (AdColonyVideo.video_ad.zone_info.usesVirtualCurrency()) {
                        AdColonyVideo.video_seek_to_ms = AdColonyVideo.this.video_view.getCurrentPosition();
                        AdColonyVideo.this.video_view.pause();
                        new AdColonyVideoDialog(AdColonyVideoDialog.cancel_v4vc, AdColonyVideo.this);
                    } else {
                        AdColonyVideo.active = false;
                        AdColonyVideo.this.finish();
                        AdColonyVideo.video_ad.onFinished(false);
                    }
                    break;
            }
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            if (AdColonyVideoDialog.current != null) {
                AdColonyVideoDialog.current.onTouchEvent(event);
            } else if (event.getAction() == 0 && this.selected_button == 0) {
                if (AdColonyVideo.video_finished) {
                    int x = (int) (event.getX() / this.bitmap_scale);
                    int y = (int) (event.getY() / this.bitmap_scale);
                    if (y >= 238 && y < 308) {
                        int index = 0;
                        if (x >= this.left_margin && x < this.left_margin + 62) {
                            index = 1;
                        } else if (x >= this.left_margin + 78 && x < this.left_margin + 78 + 62) {
                            index = 2;
                        } else if (x >= this.left_margin + 78 + 78 && x < this.left_margin + 78 + 78 + 62) {
                            index = 3;
                        } else if (x >= this.left_margin + 78 + 78 + 78 && x < this.left_margin + 78 + 78 + 78 + 62) {
                            index = 4;
                        }
                        this.selected_button = index;
                    }
                } else if (AdColony.skippable) {
                    int x2 = (int) event.getX();
                    int y2 = (int) event.getY();
                    AdColonyVideo.this.video_view.getDrawingRect(this.bounds);
                    if (x2 >= this.bounds.width() - AdColonyVideo.video_ad.img_exit_normal.width && y2 <= AdColonyVideo.video_ad.img_exit_normal.height) {
                        this.selected_button = 10;
                    }
                }
                if (this.selected_button > 0) {
                    this.on_button_press_handler.sendMessageDelayed(this.on_button_press_handler.obtainMessage(this.selected_button), 250L);
                    invalidate();
                }
            }
            return true;
        }

        public void adjustSize() {
            if (AdColonyVideo.this.video_view != null) {
                if (this.video_duration_ms <= 0) {
                    this.video_duration_ms = AdColonyVideo.this.video_view.getDuration();
                }
                AdColonyVideo.this.video_view.getDrawingRect(this.bounds);
                if (this.bounds.width() != AdColonyVideo.video_width || this.bounds.height() != AdColonyVideo.video_height) {
                    AdColonyVideo.video_width = this.bounds.width();
                    AdColonyVideo.video_height = this.bounds.height();
                    setLayoutParams(new FrameLayout.LayoutParams(AdColonyVideo.video_width, AdColonyVideo.video_height, 17));
                    this.request_adjustment = true;
                }
                double icon_scale = ((double) this.bounds.height()) / 320.0d;
                AdColonyVideo.video_ad.img_exit_normal.resize(icon_scale);
                AdColonyVideo.video_ad.img_exit_pressed.resize(icon_scale);
            }
            if (this.request_adjustment) {
                this.request_adjustment = false;
                this.bitmap_scale = AdColonyVideo.video_height / this.original_background.getWidth();
                float alt_scale = AdColonyVideo.video_width / this.original_background.getHeight();
                if (alt_scale < this.bitmap_scale) {
                    this.bitmap_scale = alt_scale;
                }
                if (this.bitmap_scale == 0.0f) {
                    this.bitmap_scale = 1.0f;
                }
                int bitmap_width = (int) (this.original_background.getWidth() * this.bitmap_scale);
                int bitmap_height = (int) (this.original_background.getHeight() * this.bitmap_scale);
                this.scaled_background = Bitmap.createScaledBitmap(this.original_background, bitmap_width, bitmap_height, true);
                this.left_margin = (AdColonyVideo.video_width - bitmap_height) / 2;
                this.matrix.setRotate(-90.0f);
                this.matrix.postTranslate((AdColonyVideo.video_width - bitmap_height) / 2, bitmap_width);
                this.left_margin += 92;
                int new_w = (int) (70.0f * this.bitmap_scale);
                int new_h = (int) (62.0f * this.bitmap_scale);
                for (int i = 0; i < 4; i++) {
                    this.scaled_normal_buttons[i] = Bitmap.createScaledBitmap(this.original_normal_buttons[i], new_w, new_h, true);
                    this.scaled_pressed_buttons[i] = Bitmap.createScaledBitmap(this.original_pressed_buttons[i], new_w, new_h, true);
                    this.button_matrices[i].setRotate(-90.0f);
                    this.button_matrices[i].postTranslate((this.left_margin + (i * 78)) * this.bitmap_scale, 308.0f * this.bitmap_scale);
                }
            }
        }

        public void onAdColonyVideoFinished() {
            AdColonyVideo.video_finished = true;
            AdColonyVideoDialog.current = null;
            requestFocus();
            invalidate();
        }

        @Override
        public void onCompletion(MediaPlayer player) {
            AdColony.logInfo("AdColony video finished.");
            ReportingManager.logVideoImpression(AdColonyVideo.video_ad, AdColonyVideo.is_replay);
            onAdColonyVideoFinished();
        }

        @Override
        public boolean onError(MediaPlayer mp, int what, int extra) {
            AdColony.logError("Error playing AdColony video.");
            AdColonyVideo.active = false;
            AdColonyVideo.this.finish();
            AdColonyVideo.video_ad.onFinished(false);
            return true;
        }
    }
}
