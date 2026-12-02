package com.tapjoy;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.Dialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Typeface;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.view.KeyEvent;
import android.widget.ImageView;
import android.widget.RelativeLayout;
import android.widget.TextView;
import android.widget.VideoView;
import java.util.Timer;
import java.util.TimerTask;

public class TapjoyVideoView extends Activity implements MediaPlayer.OnCompletionListener, MediaPlayer.OnErrorListener, MediaPlayer.OnPreparedListener {
    private static final String BUNDLE_DIALOG_SHOWING = "dialog_showing";
    private static final String BUNDLE_SEEK_TIME = "seek_time";
    private static final int DIALOG_WARNING_ID = 0;
    private static final String TAG = "VideoView";
    private static TapjoyVideoObject videoData;
    private static final String videoSecondsText = " seconds";
    private static final String videoWillResumeText = "";
    Dialog dialog;
    private RelativeLayout relativeLayout;
    private ImageView tapjoyImage;
    private Bitmap watermark;
    private static boolean videoError = false;
    private static boolean streamingVideo = false;
    static int textSize = 16;
    private VideoView videoView = null;
    private TextView overlayText = null;
    private String videoURL = null;
    private String webviewURL = null;
    private String cancelMessage = "Currency will not be awarded, are you sure you want to cancel the video?";
    Timer timer = null;
    private boolean dialogShowing = false;
    private boolean sendClick = false;
    private boolean clickRequestSuccess = false;
    private boolean allowBackKey = false;
    private boolean shouldDismiss = false;
    private int timeRemaining = 0;
    private int seekTime = 0;
    final Handler mHandler = new Handler();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        TapjoyLog.i(TAG, "onCreate");
        super.onCreate(savedInstanceState);
        TapjoyConnectCore.viewWillOpen(3);
        if (savedInstanceState != null) {
            TapjoyLog.i(TAG, "*** Loading saved data from bundle ***");
            this.seekTime = savedInstanceState.getInt(BUNDLE_SEEK_TIME);
            this.dialogShowing = savedInstanceState.getBoolean(BUNDLE_DIALOG_SHOWING);
        }
        Bundle extras = getIntent().getExtras();
        if (extras != null) {
            videoData = (TapjoyVideoObject) extras.getSerializable(TapjoyConstants.EXTRA_VIDEO_DATA);
            this.videoURL = extras.getString(TapjoyConstants.EXTRA_VIDEO_URL);
            if (extras.containsKey(TapjoyConstants.EXTRA_VIDEO_CANCEL_MESSAGE)) {
                this.cancelMessage = extras.getString(TapjoyConstants.EXTRA_VIDEO_CANCEL_MESSAGE);
            }
            if (extras.containsKey(TapjoyConstants.EXTRA_VIDEO_SHOULD_DISMISS)) {
                this.shouldDismiss = extras.getBoolean(TapjoyConstants.EXTRA_VIDEO_SHOULD_DISMISS);
            }
        }
        TapjoyLog.i(TAG, "dialogShowing: " + this.dialogShowing + ", seekTime: " + this.seekTime);
        if (videoData != null) {
            this.sendClick = true;
            streamingVideo = false;
            if (TapjoyVideo.getInstance() == null) {
                TapjoyLog.i(TAG, "null video");
                finishWithResult(false);
                return;
            }
            this.videoURL = videoData.dataLocation;
            this.webviewURL = videoData.webviewURL;
            if (this.videoURL == null || this.videoURL.length() == 0) {
                TapjoyLog.i(TAG, "no cached video, try streaming video at location: " + videoData.videoURL);
                this.videoURL = videoData.videoURL;
                streamingVideo = true;
            }
            TapjoyLog.i(TAG, "videoPath: " + this.videoURL);
        } else if (this.videoURL != null) {
            streamingVideo = true;
            this.sendClick = false;
            TapjoyLog.i(TAG, "playing video only: " + this.videoURL);
        }
        requestWindowFeature(1);
        this.relativeLayout = new RelativeLayout(this);
        RelativeLayout.LayoutParams params = new RelativeLayout.LayoutParams(-1, -1);
        this.relativeLayout.setLayoutParams(params);
        setContentView(this.relativeLayout);
        if (Build.VERSION.SDK_INT > 3) {
            TapjoyDisplayMetricsUtil displayMetricsUtil = new TapjoyDisplayMetricsUtil(this);
            int deviceScreenLayoutSize = displayMetricsUtil.getScreenLayoutSize();
            TapjoyLog.i(TAG, "deviceScreenLayoutSize: " + deviceScreenLayoutSize);
            if (deviceScreenLayoutSize == 4) {
                textSize = 32;
            }
        }
        initVideoView();
        TapjoyLog.i(TAG, "onCreate DONE");
        TapjoyConnectCore.viewDidOpen(3);
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (this.videoView.isPlaying()) {
            TapjoyLog.i(TAG, "onPause");
            this.seekTime = this.videoView.getCurrentPosition();
            TapjoyLog.i(TAG, "seekTime: " + this.seekTime);
        }
    }

    @Override
    protected void onResume() {
        TapjoyLog.i(TAG, "onResume");
        super.onResume();
        setRequestedOrientation(0);
        if (this.seekTime > 0) {
            TapjoyLog.i(TAG, "seekTime: " + this.seekTime);
            this.videoView.seekTo(this.seekTime);
            if (!this.dialogShowing || this.dialog == null || !this.dialog.isShowing()) {
                this.videoView.start();
            }
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing()) {
            TapjoyConnectCore.viewWillClose(3);
            TapjoyConnectCore.viewDidClose(3);
        }
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        TapjoyLog.i(TAG, "*** onSaveInstanceState ***");
        TapjoyLog.i(TAG, "dialogShowing: " + this.dialogShowing + ", seekTime: " + this.seekTime);
        outState.putBoolean(BUNDLE_DIALOG_SHOWING, this.dialogShowing);
        outState.putInt(BUNDLE_SEEK_TIME, this.seekTime);
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        TapjoyLog.i(TAG, "onWindowFocusChanged");
        super.onWindowFocusChanged(hasFocus);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        TapjoyLog.i(TAG, "onActivityResult requestCode:" + requestCode + ", resultCode: " + resultCode);
        Bundle extras = null;
        if (data != null) {
            extras = data.getExtras();
        }
        String result = extras != null ? extras.getString(TJAdUnitConstants.EXTRA_RESULT) : null;
        if (result == null || result.length() == 0 || result.equals(TapjoyConstants.TJC_VIDEO_OFFER_WALL_URL)) {
            finishWithResult(true);
        } else if (result.equals(TapjoyConstants.TJC_VIDEO_TJVIDEO_URL)) {
            initVideoView();
        }
    }

    private void initVideoView() {
        this.relativeLayout.removeAllViews();
        this.relativeLayout.setBackgroundColor(-16777216);
        if (this.videoView == null && this.overlayText == null) {
            this.tapjoyImage = new ImageView(this);
            this.watermark = TapjoyVideo.getWatermarkImage();
            if (this.watermark != null) {
                this.tapjoyImage.setImageBitmap(this.watermark);
            }
            RelativeLayout.LayoutParams imageParams = new RelativeLayout.LayoutParams(-2, -2);
            imageParams.addRule(12);
            imageParams.addRule(11);
            this.tapjoyImage.setLayoutParams(imageParams);
            this.videoView = new VideoView(this);
            this.videoView.setOnCompletionListener(this);
            this.videoView.setOnErrorListener(this);
            this.videoView.setOnPreparedListener(this);
            if (streamingVideo) {
                TapjoyLog.i(TAG, "streaming video: " + this.videoURL);
                this.videoView.setVideoURI(Uri.parse(this.videoURL));
            } else {
                TapjoyLog.i(TAG, "cached video: " + this.videoURL);
                this.videoView.setVideoPath(this.videoURL);
            }
            RelativeLayout.LayoutParams layoutParams = new RelativeLayout.LayoutParams(-2, -2);
            layoutParams.addRule(13);
            this.videoView.setLayoutParams(layoutParams);
            this.timeRemaining = this.videoView.getDuration() / 1000;
            TapjoyLog.i(TAG, "videoView.getDuration(): " + this.videoView.getDuration());
            TapjoyLog.i(TAG, "timeRemaining: " + this.timeRemaining);
            this.overlayText = new TextView(this);
            this.overlayText.setTextSize(textSize);
            this.overlayText.setTypeface(Typeface.create("default", 1), 1);
            RelativeLayout.LayoutParams textParams = new RelativeLayout.LayoutParams(-2, -2);
            textParams.addRule(12);
            this.overlayText.setLayoutParams(textParams);
        }
        startVideo();
        this.relativeLayout.addView(this.videoView);
        this.relativeLayout.addView(this.tapjoyImage);
        this.relativeLayout.addView(this.overlayText);
    }

    private void showVideoCompletionScreen() {
        if (this.shouldDismiss) {
            finishWithResult(true);
            return;
        }
        Intent intent = new Intent(this, TJAdUnitView.class);
        intent.putExtra(TJAdUnitConstants.EXTRA_VIEW_TYPE, 4);
        intent.putExtra("url", this.webviewURL);
        intent.putExtra(TJAdUnitConstants.EXTRA_LEGACY_VIEW, true);
        startActivityForResult(intent, 0);
    }

    private void startVideo() {
        this.videoView.requestFocus();
        if (this.dialogShowing) {
            this.videoView.seekTo(this.seekTime);
            TapjoyLog.i(TAG, "dialog is showing -- don't start");
        } else {
            TapjoyLog.i(TAG, "start");
            this.videoView.seekTo(0);
            this.videoView.start();
            TapjoyVideo.videoNotifierStart();
        }
        if (this.timer != null) {
            this.timer.cancel();
        }
        this.timer = new Timer();
        this.timer.schedule(new RemainingTime(), 500L, 100L);
        this.clickRequestSuccess = false;
        if (this.sendClick) {
            new Thread(new Runnable() {
                @Override
                public void run() {
                    TapjoyLog.i(TapjoyVideoView.TAG, "SENDING CLICK...");
                    TapjoyHttpURLResponse response = new TapjoyURLConnection().getResponseFromURL(TapjoyVideoView.videoData.clickURL);
                    if (response.response != null && response.response.contains("OK")) {
                        TapjoyLog.i(TapjoyVideoView.TAG, "CLICK REQUEST SUCCESS!");
                        TapjoyVideoView.this.clickRequestSuccess = true;
                    }
                }
            }).start();
            this.sendClick = false;
        }
    }

    final Runnable mUpdateResults = new Runnable() {
        @Override
        public void run() {
            TapjoyVideoView.this.overlayText.setText("" + TapjoyVideoView.this.getRemainingVideoTime() + TapjoyVideoView.videoSecondsText);
        }
    };

    private void finishWithResult(boolean result) {
        Intent returnIntent = new Intent();
        returnIntent.putExtra(TJAdUnitConstants.EXTRA_RESULT, result);
        returnIntent.putExtra(TJAdUnitConstants.EXTRA_CALLBACK_ID, getIntent().getStringExtra(TJAdUnitConstants.EXTRA_CALLBACK_ID));
        setResult(-1, returnIntent);
        finish();
    }

    private int getRemainingVideoTime() {
        int timeRemaining = (this.videoView.getDuration() - this.videoView.getCurrentPosition()) / 1000;
        if (timeRemaining < 0) {
            return 0;
        }
        return timeRemaining;
    }

    private class RemainingTime extends TimerTask {
        private RemainingTime() {
        }

        @Override
        public void run() {
            TapjoyVideoView.this.mHandler.post(TapjoyVideoView.this.mUpdateResults);
        }
    }

    @Override
    public void onPrepared(MediaPlayer mp) {
        TapjoyLog.i(TAG, "onPrepared");
    }

    @Override
    public boolean onError(MediaPlayer mp, int what, int extra) {
        videoError = true;
        TapjoyLog.i(TAG, "onError");
        TapjoyVideo.videoNotifierError(3);
        this.allowBackKey = true;
        if (this.timer != null) {
            this.timer.cancel();
            return false;
        }
        return false;
    }

    @Override
    public void onCompletion(MediaPlayer mp) {
        TapjoyLog.i(TAG, "onCompletion");
        if (this.timer != null) {
            this.timer.cancel();
        }
        showVideoCompletionScreen();
        if (!videoError) {
            TapjoyVideo.videoNotifierComplete();
            new Thread(new Runnable() {
                @Override
                public void run() {
                    if (TapjoyVideoView.this.clickRequestSuccess) {
                        TapjoyConnectCore.getInstance().actionComplete(TapjoyVideoView.videoData.offerID);
                    }
                }
            }).start();
        }
        videoError = false;
        this.allowBackKey = true;
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == 4) {
            if (!this.allowBackKey && this.cancelMessage != null && this.cancelMessage.length() > 0) {
                this.seekTime = this.videoView.getCurrentPosition();
                this.videoView.pause();
                this.dialogShowing = true;
                showDialog(0);
                TapjoyLog.i(TAG, "PAUSE VIDEO time: " + this.seekTime);
                TapjoyLog.i(TAG, "currentPosition: " + this.videoView.getCurrentPosition());
                TapjoyLog.i(TAG, "duration: " + this.videoView.getDuration() + ", elapsed: " + (this.videoView.getDuration() - this.videoView.getCurrentPosition()));
                return true;
            }
            if (this.videoView.isPlaying()) {
                this.videoView.stopPlayback();
                showVideoCompletionScreen();
                if (this.timer == null) {
                    return true;
                }
                this.timer.cancel();
                return true;
            }
        }
        return super.onKeyDown(keyCode, event);
    }

    @Override
    protected Dialog onCreateDialog(int id) {
        TapjoyLog.i(TAG, "dialog onCreateDialog");
        if (!this.dialogShowing) {
            return this.dialog;
        }
        switch (id) {
            case 0:
                this.dialog = new AlertDialog.Builder(this).setTitle("Cancel Video?").setMessage(this.cancelMessage).setNegativeButton("End", new DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(DialogInterface dialog, int whichButton) {
                        TapjoyVideoView.this.finishWithResult(false);
                    }
                }).setPositiveButton("Resume", new DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(DialogInterface dialog, int whichButton) {
                        dialog.dismiss();
                        TapjoyVideoView.this.videoView.seekTo(TapjoyVideoView.this.seekTime);
                        TapjoyVideoView.this.videoView.start();
                        TapjoyVideoView.this.dialogShowing = false;
                        TapjoyLog.i(TapjoyVideoView.TAG, "RESUME VIDEO time: " + TapjoyVideoView.this.seekTime);
                        TapjoyLog.i(TapjoyVideoView.TAG, "currentPosition: " + TapjoyVideoView.this.videoView.getCurrentPosition());
                        TapjoyLog.i(TapjoyVideoView.TAG, "duration: " + TapjoyVideoView.this.videoView.getDuration() + ", elapsed: " + (TapjoyVideoView.this.videoView.getDuration() - TapjoyVideoView.this.videoView.getCurrentPosition()));
                    }
                }).create();
                this.dialog.setOnCancelListener(new DialogInterface.OnCancelListener() {
                    @Override
                    public void onCancel(DialogInterface dialog) {
                        TapjoyLog.i(TapjoyVideoView.TAG, "dialog onCancel");
                        dialog.dismiss();
                        TapjoyVideoView.this.videoView.seekTo(TapjoyVideoView.this.seekTime);
                        TapjoyVideoView.this.videoView.start();
                        TapjoyVideoView.this.dialogShowing = false;
                    }
                });
                this.dialog.show();
                this.dialogShowing = true;
                break;
            default:
                this.dialog = null;
                break;
        }
        return this.dialog;
    }
}
