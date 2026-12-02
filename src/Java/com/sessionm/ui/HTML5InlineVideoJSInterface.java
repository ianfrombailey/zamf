package com.sessionm.ui;

import android.app.Activity;
import android.media.MediaPlayer;
import android.net.Uri;
import android.util.Log;
import android.view.ViewGroup;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import android.widget.FrameLayout;
import android.widget.VideoView;
import java.util.Locale;
import java.util.Timer;
import java.util.TimerTask;

public class HTML5InlineVideoJSInterface {
    protected static final String TAG = "SessionM.Video";
    protected Activity mActivity;
    protected String mEventCallback;
    protected FrameLayout.LayoutParams mLayoutParams;
    protected TimerTask mProgressTask;
    protected Timer mProgressTimer;
    protected Uri mUri;
    protected VideoView mVideoView;
    protected WebView mWebView;
    protected boolean mReady = false;
    protected boolean mPlaying = false;
    protected boolean mVideoError = false;
    protected int mVideoErrorWhat = 0;
    protected int mVideoErrorExtra = 0;

    public HTML5InlineVideoJSInterface(Activity activity, WebView webView) {
        this.mActivity = activity;
        this.mWebView = webView;
    }

    public void finalize() {
        destroy();
    }

    public synchronized void destroy() {
        dismiss();
        this.mVideoView = null;
        this.mActivity = null;
    }

    @JavascriptInterface
    public synchronized void dismiss() {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "dismiss video called");
        }
        this.mReady = false;
        this.mPlaying = false;
        if (this.mVideoView != null) {
            if (this.mVideoView.isPlaying()) {
                this.mVideoView.stopPlayback();
            }
            ViewGroup viewGroup = (ViewGroup) this.mVideoView.getParent();
            if (viewGroup != null) {
                viewGroup.removeView(this.mVideoView);
            } else if (Log.isLoggable(TAG, 5)) {
                Log.w(TAG, "video view had no parent?");
            }
            this.mVideoView = null;
        }
        if (this.mProgressTask != null) {
            this.mProgressTask.cancel();
            this.mProgressTask = null;
        }
        if (this.mProgressTimer != null) {
            this.mProgressTimer.cancel();
            this.mProgressTimer = null;
        }
        this.mLayoutParams = null;
        this.mEventCallback = null;
        this.mUri = null;
    }

    @JavascriptInterface
    public synchronized void setup(final String eventCallback, final int x, final int y, final int height, final int width, final String url) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format(Locale.US, "video setup for %s", eventCallback));
        }
        if (this.mActivity != null) {
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (HTML5InlineVideoJSInterface.this.mUri != null) {
                        if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 3)) {
                            Log.d(HTML5InlineVideoJSInterface.TAG, String.format(Locale.US, "removing video %s", HTML5InlineVideoJSInterface.this.mUri.toString()));
                        }
                        HTML5InlineVideoJSInterface.this.dismiss();
                    }
                    HTML5InlineVideoJSInterface.this.mUri = Uri.parse(eventCallback);
                    HTML5InlineVideoJSInterface.this.mEventCallback = url;
                    HTML5InlineVideoJSInterface.this.mLayoutParams = new FrameLayout.LayoutParams(HTML5InlineVideoJSInterface.this.convertDpToPixels(height), HTML5InlineVideoJSInterface.this.convertDpToPixels(width));
                    HTML5InlineVideoJSInterface.this.mLayoutParams.leftMargin = HTML5InlineVideoJSInterface.this.convertDpToPixels(x);
                    HTML5InlineVideoJSInterface.this.mLayoutParams.topMargin = HTML5InlineVideoJSInterface.this.convertDpToPixels(y);
                    HTML5InlineVideoJSInterface.this.mLayoutParams.gravity = 51;
                    HTML5InlineVideoJSInterface.this.mVideoView = new VideoView(HTML5InlineVideoJSInterface.this.mActivity);
                    HTML5InlineVideoJSInterface.this.mVideoView.setZOrderMediaOverlay(true);
                    HTML5InlineVideoJSInterface.this.mVideoView.setVideoURI(HTML5InlineVideoJSInterface.this.mUri);
                    HTML5InlineVideoJSInterface.this.mVideoView.setZOrderOnTop(true);
                    HTML5InlineVideoJSInterface.this.mVideoView.setLayoutParams(HTML5InlineVideoJSInterface.this.mLayoutParams);
                    HTML5InlineVideoJSInterface.this.mVideoView.setOnPreparedListener(new MediaPlayer.OnPreparedListener() {
                        @Override
                        public void onPrepared(MediaPlayer mediaPlayer) {
                            if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 3)) {
                                Log.d(HTML5InlineVideoJSInterface.TAG, "video is ready for playback");
                            }
                            HTML5InlineVideoJSInterface.this.mReady = true;
                            HTML5InlineVideoJSInterface.this.notifyWebView("ready");
                            if (HTML5InlineVideoJSInterface.this.mPlaying) {
                                HTML5InlineVideoJSInterface.this.show();
                                HTML5InlineVideoJSInterface.this.playVideo();
                            }
                        }
                    });
                    HTML5InlineVideoJSInterface.this.mVideoView.setOnCompletionListener(new MediaPlayer.OnCompletionListener() {
                        @Override
                        public void onCompletion(MediaPlayer mediaPlayer) {
                            if (!HTML5InlineVideoJSInterface.this.mVideoError) {
                                if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 3)) {
                                    Log.d(HTML5InlineVideoJSInterface.TAG, "video completed");
                                }
                                HTML5InlineVideoJSInterface.this.pauseVideo();
                                HTML5InlineVideoJSInterface.this.notifyWebView("complete");
                            }
                        }
                    });
                    HTML5InlineVideoJSInterface.this.mVideoView.setOnErrorListener(new MediaPlayer.OnErrorListener() {
                        @Override
                        public boolean onError(MediaPlayer mediaPlayer, int i5, int i6) {
                            if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 3)) {
                                Log.d(HTML5InlineVideoJSInterface.TAG, String.format(Locale.US, "video error, what: %d extra: %d", Integer.valueOf(i5), Integer.valueOf(i6)));
                            }
                            HTML5InlineVideoJSInterface.this.mVideoErrorWhat = i5;
                            HTML5InlineVideoJSInterface.this.mVideoErrorExtra = i6;
                            HTML5InlineVideoJSInterface.this.mVideoError = true;
                            HTML5InlineVideoJSInterface.this.notifyWebView("error");
                            HTML5InlineVideoJSInterface.this.remove();
                            return false;
                        }
                    });
                    HTML5InlineVideoJSInterface.this.mProgressTimer = new Timer();
                    ((ViewGroup) HTML5InlineVideoJSInterface.this.mWebView.getParent()).addView(HTML5InlineVideoJSInterface.this.mVideoView);
                }
            });
        }
    }

    @JavascriptInterface
    public synchronized void play() {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "play video");
        }
        if (this.mActivity != null) {
            this.mPlaying = true;
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (HTML5InlineVideoJSInterface.this.mReady) {
                        HTML5InlineVideoJSInterface.this.playVideo();
                    } else if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 5)) {
                        Log.w(HTML5InlineVideoJSInterface.TAG, "trying to play video before video is ready for playback");
                    }
                }
            });
        }
    }

    @JavascriptInterface
    public void remove() {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "remove video");
        }
        if (this.mActivity != null) {
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    HTML5InlineVideoJSInterface.this.dismiss();
                }
            });
        }
    }

    @JavascriptInterface
    public synchronized void pause() {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "pause video");
        }
        if (this.mActivity != null) {
            this.mPlaying = false;
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (HTML5InlineVideoJSInterface.this.mReady) {
                        HTML5InlineVideoJSInterface.this.pauseVideo();
                    } else if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 5)) {
                        Log.w(HTML5InlineVideoJSInterface.TAG, "trying to pause video before video is read for playback");
                    }
                }
            });
        }
    }

    @JavascriptInterface
    public synchronized void seek(final int msec) {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "seeking video");
        }
        if (this.mActivity != null) {
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (!HTML5InlineVideoJSInterface.this.mReady) {
                        if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 5)) {
                            Log.w(HTML5InlineVideoJSInterface.TAG, "trying to seek before video is ready for playback");
                        }
                    } else {
                        HTML5InlineVideoJSInterface.this.mVideoView.seekTo(msec);
                        HTML5InlineVideoJSInterface.this.notifyWebView("seeking");
                    }
                }
            });
        }
    }

    @JavascriptInterface
    public synchronized void move(final int x, final int y) {
        this.mActivity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (HTML5InlineVideoJSInterface.this.mVideoView == null) {
                    if (Log.isLoggable(HTML5InlineVideoJSInterface.TAG, 5)) {
                        Log.w(HTML5InlineVideoJSInterface.TAG, "trying to move video view before it is initialized");
                        return;
                    }
                    return;
                }
                HTML5InlineVideoJSInterface.this.mLayoutParams.leftMargin = HTML5InlineVideoJSInterface.this.convertDpToPixels(x);
                HTML5InlineVideoJSInterface.this.mLayoutParams.topMargin = HTML5InlineVideoJSInterface.this.convertDpToPixels(y);
                HTML5InlineVideoJSInterface.this.mVideoView.setLayoutParams(HTML5InlineVideoJSInterface.this.mLayoutParams);
                Log.i(HTML5InlineVideoJSInterface.TAG, "video is playing: " + HTML5InlineVideoJSInterface.this.mPlaying + " is ready: " + HTML5InlineVideoJSInterface.this.mReady + " x: " + x + " y: " + y);
                if (x >= 0 && y >= 0) {
                    HTML5InlineVideoJSInterface.this.notifyWebView("moved");
                    return;
                }
                HTML5InlineVideoJSInterface.this.mVideoError = true;
                HTML5InlineVideoJSInterface.this.notifyWebView("error");
                HTML5InlineVideoJSInterface.this.remove();
            }
        });
    }

    @JavascriptInterface
    public synchronized int getX() {
        return (this.mVideoView == null || !this.mReady) ? 0 : convertPixelsToDp(this.mVideoView.getLeft());
    }

    @JavascriptInterface
    public synchronized int getY() {
        return (this.mVideoView == null || !this.mReady) ? 0 : convertPixelsToDp(this.mVideoView.getTop());
    }

    @JavascriptInterface
    public synchronized int getWidth() {
        return (this.mVideoView == null || !this.mReady) ? 0 : convertPixelsToDp(this.mVideoView.getWidth());
    }

    @JavascriptInterface
    public synchronized int getHeight() {
        return (this.mVideoView == null || !this.mReady) ? 0 : convertPixelsToDp(this.mVideoView.getHeight());
    }

    @JavascriptInterface
    public synchronized boolean ready() {
        return this.mReady;
    }

    @JavascriptInterface
    public synchronized boolean playing() {
        return this.mReady && this.mVideoView.isPlaying();
    }

    @JavascriptInterface
    public synchronized int duration() {
        return this.mReady ? this.mVideoView.getDuration() : 0;
    }

    @JavascriptInterface
    public synchronized int currentTime() {
        return this.mReady ? this.mVideoView.getCurrentPosition() : 0;
    }

    @JavascriptInterface
    public synchronized int videoErrorWhat() {
        return this.mVideoErrorWhat;
    }

    @JavascriptInterface
    public synchronized int videoErrorExtra() {
        return this.mVideoErrorExtra;
    }

    @JavascriptInterface
    public synchronized int percentageComplete() {
        int i = 100;
        if (!this.mReady || this.mVideoView == null || this.mVideoView.getDuration() <= 0 || this.mVideoView.getCurrentPosition() <= 0) {
            i = 0;
        } else {
            int currentPosition = (int) ((100.0d * ((double) this.mVideoView.getCurrentPosition())) / ((double) this.mVideoView.getDuration()));
            if (currentPosition <= 100) {
                i = currentPosition;
            }
        }
        return i;
    }

    @JavascriptInterface
    public synchronized void hide() {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, String.format(Locale.US, TAG, "hide video called"));
        }
        if (this.mActivity != null) {
            this.mPlaying = false;
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (HTML5InlineVideoJSInterface.this.mReady) {
                        HTML5InlineVideoJSInterface.this.mVideoView.setVisibility(8);
                    }
                }
            });
        }
    }

    @JavascriptInterface
    public synchronized void show() {
        if (Log.isLoggable(TAG, 3)) {
            Log.d(TAG, "show video");
        }
        if (this.mActivity != null) {
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (HTML5InlineVideoJSInterface.this.mReady) {
                        HTML5InlineVideoJSInterface.this.mVideoView.setVisibility(0);
                    }
                }
            });
        }
    }

    private void notifyWebView(final String name) {
        if (this.mActivity != null) {
            this.mActivity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (HTML5InlineVideoJSInterface.this.mWebView != null) {
                        try {
                            HTML5InlineVideoJSInterface.this.mWebView.loadUrl("javascript:" + HTML5InlineVideoJSInterface.this.mEventCallback + "(\"" + name + "\")");
                        } catch (NullPointerException e) {
                            Log.e(HTML5InlineVideoJSInterface.TAG, "NPE from web view, error: " + e);
                        }
                    }
                }
            });
        }
    }

    private synchronized int convertDpToPixels(int i) {
        return this.mActivity == null ? 0 : (int) ((this.mActivity.getResources().getDisplayMetrics().density * i) + 0.5f);
    }

    private synchronized int convertPixelsToDp(int i) {
        int i2 = 0;
        if (this.mActivity != null && this.mActivity.getResources().getDisplayMetrics().density != 0.0f) {
            i2 = (int) ((i / this.mActivity.getResources().getDisplayMetrics().density) + 0.5f);
        }
        return i2;
    }

    private void playVideo() {
        if (this.mReady && this.mVideoView != null && !this.mVideoView.isPlaying()) {
            this.mVideoView.start();
            checkProgress();
            notifyWebView("playing");
        }
    }

    private void pauseVideo() {
        if (this.mReady && this.mVideoView != null && this.mVideoView.isPlaying()) {
            this.mVideoView.pause();
            checkProgress();
            notifyWebView("paused");
        }
    }

    private void addProgressTask() {
        this.mProgressTask = new VideoProgressTask();
        this.mProgressTimer.scheduleAtFixedRate(this.mProgressTask, 100L, 1000L);
    }

    private void removeProgressTask() {
        this.mProgressTask.cancel();
        this.mProgressTask = null;
        this.mProgressTimer.purge();
    }

    private void checkProgress() {
        if (this.mProgressTimer != null) {
            if (this.mVideoView != null && this.mReady && this.mVideoView.isPlaying()) {
                if (this.mProgressTask == null) {
                    addProgressTask();
                }
            } else if (this.mProgressTask != null || this.mVideoView.isPlaying()) {
                removeProgressTask();
            }
        }
    }

    private class VideoProgressTask extends TimerTask {
        private VideoProgressTask() {
        }

        @Override
        public void run() {
            HTML5InlineVideoJSInterface.this.notifyWebView("timeupdate");
            HTML5InlineVideoJSInterface.this.checkProgress();
        }
    }
}
