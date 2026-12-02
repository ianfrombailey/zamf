package com.jirbo.adcolony;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.media.MediaPlayer;
import android.net.Uri;
import android.util.AttributeSet;
import android.util.Log;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.widget.MediaController;
import java.io.FileDescriptor;
import java.io.IOException;

class CustomVideoView extends SurfaceView implements MediaController.MediaPlayerControl {
    static final int STATE_ERROR = -1;
    static final int STATE_IDLE = 0;
    static final int STATE_PAUSED = 4;
    static final int STATE_PLAYBACK_COMPLETED = 5;
    static final int STATE_PLAYING = 3;
    static final int STATE_PREPARED = 2;
    static final int STATE_PREPARING = 1;
    static final int STATE_RESUME = 7;
    static final int STATE_SUSPEND = 6;
    static final int STATE_SUSPEND_UNSUPPORTED = 8;
    String TAG;
    FileDescriptor fd;
    private MediaPlayer.OnBufferingUpdateListener mBufferingUpdateListener;
    boolean mCanPause;
    boolean mCanSeekBack;
    boolean mCanSeekForward;
    private MediaPlayer.OnCompletionListener mCompletionListener;
    int mCurrentBufferPercentage;
    int mCurrentState;
    int mDuration;
    private MediaPlayer.OnErrorListener mErrorListener;
    MediaController mMediaController;
    MediaPlayer mMediaPlayer;
    MediaPlayer.OnCompletionListener mOnCompletionListener;
    MediaPlayer.OnErrorListener mOnErrorListener;
    MediaPlayer.OnPreparedListener mOnPreparedListener;
    MediaPlayer.OnPreparedListener mPreparedListener;
    SurfaceHolder.Callback mSHCallback;
    int mSeekWhenPrepared;
    MediaPlayer.OnVideoSizeChangedListener mSizeChangedListener;
    int mStateWhenSuspended;
    int mSurfaceHeight;
    SurfaceHolder mSurfaceHolder;
    int mSurfaceWidth;
    int mTargetState;
    Uri mUri;
    int mVideoHeight;
    int mVideoWidth;

    CustomVideoView(Context context) {
        super(context);
        this.TAG = "CustomVideoView";
        this.mCurrentState = 0;
        this.mTargetState = 0;
        this.mSurfaceHolder = null;
        this.mMediaPlayer = null;
        this.mSizeChangedListener = new MediaPlayer.OnVideoSizeChangedListener() {
            @Override
            public void onVideoSizeChanged(MediaPlayer mp, int width, int height) {
                CustomVideoView.this.mVideoWidth = mp.getVideoWidth();
                CustomVideoView.this.mVideoHeight = mp.getVideoHeight();
                if (CustomVideoView.this.mVideoWidth != 0 && CustomVideoView.this.mVideoHeight != 0) {
                    CustomVideoView.this.getHolder().setFixedSize(CustomVideoView.this.mVideoWidth, CustomVideoView.this.mVideoHeight);
                }
            }
        };
        this.mPreparedListener = new MediaPlayer.OnPreparedListener() {
            @Override
            public void onPrepared(MediaPlayer mp) {
                CustomVideoView.this.mCurrentState = 2;
                CustomVideoView customVideoView = CustomVideoView.this;
                CustomVideoView customVideoView2 = CustomVideoView.this;
                CustomVideoView.this.mCanSeekForward = true;
                customVideoView2.mCanSeekBack = true;
                customVideoView.mCanPause = true;
                if (CustomVideoView.this.mOnPreparedListener != null) {
                    CustomVideoView.this.mOnPreparedListener.onPrepared(CustomVideoView.this.mMediaPlayer);
                }
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.setEnabled(true);
                }
                CustomVideoView.this.mVideoWidth = mp.getVideoWidth();
                CustomVideoView.this.mVideoHeight = mp.getVideoHeight();
                int seekToPosition = CustomVideoView.this.mSeekWhenPrepared;
                if (seekToPosition != 0) {
                    CustomVideoView.this.seekTo(seekToPosition);
                }
                if (CustomVideoView.this.mVideoWidth != 0 && CustomVideoView.this.mVideoHeight != 0) {
                    CustomVideoView.this.getHolder().setFixedSize(CustomVideoView.this.mVideoWidth, CustomVideoView.this.mVideoHeight);
                    if (CustomVideoView.this.mSurfaceWidth == CustomVideoView.this.mVideoWidth && CustomVideoView.this.mSurfaceHeight == CustomVideoView.this.mVideoHeight) {
                        if (CustomVideoView.this.mTargetState == 3) {
                            CustomVideoView.this.start();
                            if (CustomVideoView.this.mMediaController != null) {
                                CustomVideoView.this.mMediaController.show();
                                return;
                            }
                            return;
                        }
                        if (!CustomVideoView.this.isPlaying()) {
                            if ((seekToPosition != 0 || CustomVideoView.this.getCurrentPosition() > 0) && CustomVideoView.this.mMediaController != null) {
                                CustomVideoView.this.mMediaController.show(0);
                                return;
                            }
                            return;
                        }
                        return;
                    }
                    return;
                }
                if (CustomVideoView.this.mTargetState == 3) {
                    CustomVideoView.this.start();
                }
            }
        };
        this.mCompletionListener = new MediaPlayer.OnCompletionListener() {
            @Override
            public void onCompletion(MediaPlayer mp) {
                CustomVideoView.this.mCurrentState = 5;
                CustomVideoView.this.mTargetState = 5;
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.hide();
                }
                if (CustomVideoView.this.mOnCompletionListener != null) {
                    CustomVideoView.this.mOnCompletionListener.onCompletion(CustomVideoView.this.mMediaPlayer);
                }
            }
        };
        this.mErrorListener = new MediaPlayer.OnErrorListener() {
            @Override
            public boolean onError(MediaPlayer mp, int framework_err, int impl_err) {
                String messageId;
                Log.d(CustomVideoView.this.TAG, "Error: " + framework_err + "," + impl_err);
                CustomVideoView.this.mCurrentState = -1;
                CustomVideoView.this.mTargetState = -1;
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.hide();
                }
                if ((CustomVideoView.this.mOnErrorListener == null || !CustomVideoView.this.mOnErrorListener.onError(CustomVideoView.this.mMediaPlayer, framework_err, impl_err)) && CustomVideoView.this.getWindowToken() != null) {
                    CustomVideoView.this.activity().getResources();
                    if (framework_err == 200) {
                        messageId = "Invalid progressive playback";
                    } else {
                        messageId = "Unknown error";
                    }
                    new AlertDialog.Builder(CustomVideoView.this.activity()).setTitle("ERROR").setMessage(messageId).setPositiveButton("OKAY", new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialog, int whichButton) {
                            if (CustomVideoView.this.mOnCompletionListener != null) {
                                CustomVideoView.this.mOnCompletionListener.onCompletion(CustomVideoView.this.mMediaPlayer);
                            }
                        }
                    }).setCancelable(false).show();
                }
                return true;
            }
        };
        this.mBufferingUpdateListener = new MediaPlayer.OnBufferingUpdateListener() {
            @Override
            public void onBufferingUpdate(MediaPlayer mp, int percent) {
                CustomVideoView.this.mCurrentBufferPercentage = percent;
            }
        };
        this.mSHCallback = new SurfaceHolder.Callback() {
            @Override
            public void surfaceChanged(SurfaceHolder holder, int format, int w, int h) {
                CustomVideoView.this.mSurfaceWidth = w;
                CustomVideoView.this.mSurfaceHeight = h;
                boolean isValidState = CustomVideoView.this.mTargetState == 3;
                boolean hasValidSize = CustomVideoView.this.mVideoWidth == w && CustomVideoView.this.mVideoHeight == h;
                if (CustomVideoView.this.mMediaPlayer != null && isValidState && hasValidSize) {
                    if (CustomVideoView.this.mSeekWhenPrepared != 0) {
                        CustomVideoView.this.seekTo(CustomVideoView.this.mSeekWhenPrepared);
                    }
                    CustomVideoView.this.start();
                    if (CustomVideoView.this.mMediaController != null) {
                        CustomVideoView.this.mMediaController.show();
                    }
                }
            }

            @Override
            public void surfaceCreated(SurfaceHolder holder) {
                CustomVideoView.this.mSurfaceHolder = holder;
                if (CustomVideoView.this.mMediaPlayer == null || CustomVideoView.this.mCurrentState != 6 || CustomVideoView.this.mTargetState != 7) {
                    CustomVideoView.this.openVideo();
                } else {
                    CustomVideoView.this.mMediaPlayer.setDisplay(CustomVideoView.this.mSurfaceHolder);
                    CustomVideoView.this.resume();
                }
            }

            @Override
            public void surfaceDestroyed(SurfaceHolder holder) {
                CustomVideoView.this.mSurfaceHolder = null;
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.hide();
                }
                if (CustomVideoView.this.mCurrentState != 6) {
                    CustomVideoView.this.release(true);
                }
            }
        };
        initVideoView();
    }

    public CustomVideoView(Context context, AttributeSet attrs) {
        this(context, attrs, 0);
        initVideoView();
    }

    public CustomVideoView(Context context, AttributeSet attrs, int defStyle) {
        super(context, attrs, defStyle);
        this.TAG = "CustomVideoView";
        this.mCurrentState = 0;
        this.mTargetState = 0;
        this.mSurfaceHolder = null;
        this.mMediaPlayer = null;
        this.mSizeChangedListener = new MediaPlayer.OnVideoSizeChangedListener() {
            @Override
            public void onVideoSizeChanged(MediaPlayer mp, int width, int height) {
                CustomVideoView.this.mVideoWidth = mp.getVideoWidth();
                CustomVideoView.this.mVideoHeight = mp.getVideoHeight();
                if (CustomVideoView.this.mVideoWidth != 0 && CustomVideoView.this.mVideoHeight != 0) {
                    CustomVideoView.this.getHolder().setFixedSize(CustomVideoView.this.mVideoWidth, CustomVideoView.this.mVideoHeight);
                }
            }
        };
        this.mPreparedListener = new MediaPlayer.OnPreparedListener() {
            @Override
            public void onPrepared(MediaPlayer mp) {
                CustomVideoView.this.mCurrentState = 2;
                CustomVideoView customVideoView = CustomVideoView.this;
                CustomVideoView customVideoView2 = CustomVideoView.this;
                CustomVideoView.this.mCanSeekForward = true;
                customVideoView2.mCanSeekBack = true;
                customVideoView.mCanPause = true;
                if (CustomVideoView.this.mOnPreparedListener != null) {
                    CustomVideoView.this.mOnPreparedListener.onPrepared(CustomVideoView.this.mMediaPlayer);
                }
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.setEnabled(true);
                }
                CustomVideoView.this.mVideoWidth = mp.getVideoWidth();
                CustomVideoView.this.mVideoHeight = mp.getVideoHeight();
                int seekToPosition = CustomVideoView.this.mSeekWhenPrepared;
                if (seekToPosition != 0) {
                    CustomVideoView.this.seekTo(seekToPosition);
                }
                if (CustomVideoView.this.mVideoWidth != 0 && CustomVideoView.this.mVideoHeight != 0) {
                    CustomVideoView.this.getHolder().setFixedSize(CustomVideoView.this.mVideoWidth, CustomVideoView.this.mVideoHeight);
                    if (CustomVideoView.this.mSurfaceWidth == CustomVideoView.this.mVideoWidth && CustomVideoView.this.mSurfaceHeight == CustomVideoView.this.mVideoHeight) {
                        if (CustomVideoView.this.mTargetState == 3) {
                            CustomVideoView.this.start();
                            if (CustomVideoView.this.mMediaController != null) {
                                CustomVideoView.this.mMediaController.show();
                                return;
                            }
                            return;
                        }
                        if (!CustomVideoView.this.isPlaying()) {
                            if ((seekToPosition != 0 || CustomVideoView.this.getCurrentPosition() > 0) && CustomVideoView.this.mMediaController != null) {
                                CustomVideoView.this.mMediaController.show(0);
                                return;
                            }
                            return;
                        }
                        return;
                    }
                    return;
                }
                if (CustomVideoView.this.mTargetState == 3) {
                    CustomVideoView.this.start();
                }
            }
        };
        this.mCompletionListener = new MediaPlayer.OnCompletionListener() {
            @Override
            public void onCompletion(MediaPlayer mp) {
                CustomVideoView.this.mCurrentState = 5;
                CustomVideoView.this.mTargetState = 5;
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.hide();
                }
                if (CustomVideoView.this.mOnCompletionListener != null) {
                    CustomVideoView.this.mOnCompletionListener.onCompletion(CustomVideoView.this.mMediaPlayer);
                }
            }
        };
        this.mErrorListener = new MediaPlayer.OnErrorListener() {
            @Override
            public boolean onError(MediaPlayer mp, int framework_err, int impl_err) {
                String messageId;
                Log.d(CustomVideoView.this.TAG, "Error: " + framework_err + "," + impl_err);
                CustomVideoView.this.mCurrentState = -1;
                CustomVideoView.this.mTargetState = -1;
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.hide();
                }
                if ((CustomVideoView.this.mOnErrorListener == null || !CustomVideoView.this.mOnErrorListener.onError(CustomVideoView.this.mMediaPlayer, framework_err, impl_err)) && CustomVideoView.this.getWindowToken() != null) {
                    CustomVideoView.this.activity().getResources();
                    if (framework_err == 200) {
                        messageId = "Invalid progressive playback";
                    } else {
                        messageId = "Unknown error";
                    }
                    new AlertDialog.Builder(CustomVideoView.this.activity()).setTitle("ERROR").setMessage(messageId).setPositiveButton("OKAY", new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialog, int whichButton) {
                            if (CustomVideoView.this.mOnCompletionListener != null) {
                                CustomVideoView.this.mOnCompletionListener.onCompletion(CustomVideoView.this.mMediaPlayer);
                            }
                        }
                    }).setCancelable(false).show();
                }
                return true;
            }
        };
        this.mBufferingUpdateListener = new MediaPlayer.OnBufferingUpdateListener() {
            @Override
            public void onBufferingUpdate(MediaPlayer mp, int percent) {
                CustomVideoView.this.mCurrentBufferPercentage = percent;
            }
        };
        this.mSHCallback = new SurfaceHolder.Callback() {
            @Override
            public void surfaceChanged(SurfaceHolder holder, int format, int w, int h) {
                CustomVideoView.this.mSurfaceWidth = w;
                CustomVideoView.this.mSurfaceHeight = h;
                boolean isValidState = CustomVideoView.this.mTargetState == 3;
                boolean hasValidSize = CustomVideoView.this.mVideoWidth == w && CustomVideoView.this.mVideoHeight == h;
                if (CustomVideoView.this.mMediaPlayer != null && isValidState && hasValidSize) {
                    if (CustomVideoView.this.mSeekWhenPrepared != 0) {
                        CustomVideoView.this.seekTo(CustomVideoView.this.mSeekWhenPrepared);
                    }
                    CustomVideoView.this.start();
                    if (CustomVideoView.this.mMediaController != null) {
                        CustomVideoView.this.mMediaController.show();
                    }
                }
            }

            @Override
            public void surfaceCreated(SurfaceHolder holder) {
                CustomVideoView.this.mSurfaceHolder = holder;
                if (CustomVideoView.this.mMediaPlayer == null || CustomVideoView.this.mCurrentState != 6 || CustomVideoView.this.mTargetState != 7) {
                    CustomVideoView.this.openVideo();
                } else {
                    CustomVideoView.this.mMediaPlayer.setDisplay(CustomVideoView.this.mSurfaceHolder);
                    CustomVideoView.this.resume();
                }
            }

            @Override
            public void surfaceDestroyed(SurfaceHolder holder) {
                CustomVideoView.this.mSurfaceHolder = null;
                if (CustomVideoView.this.mMediaController != null) {
                    CustomVideoView.this.mMediaController.hide();
                }
                if (CustomVideoView.this.mCurrentState != 6) {
                    CustomVideoView.this.release(true);
                }
            }
        };
        initVideoView();
    }

    @Override
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        int width = getDefaultSize(this.mVideoWidth, widthMeasureSpec);
        int height = getDefaultSize(this.mVideoHeight, heightMeasureSpec);
        if (this.mVideoWidth > 0 && this.mVideoHeight > 0) {
            if (this.mVideoWidth * height > this.mVideoHeight * width) {
                height = (this.mVideoHeight * width) / this.mVideoWidth;
            } else if (this.mVideoWidth * height < this.mVideoHeight * width) {
                width = (this.mVideoWidth * height) / this.mVideoHeight;
            }
        }
        setMeasuredDimension(width, height);
    }

    public int resolveAdjustedSize(int desiredSize, int measureSpec) {
        int specMode = View.MeasureSpec.getMode(measureSpec);
        int specSize = View.MeasureSpec.getSize(measureSpec);
        switch (specMode) {
            case Integer.MIN_VALUE:
                int result = Math.min(desiredSize, specSize);
                return result;
            case 0:
                return desiredSize;
            case 1073741824 /* 1073741824 */:
                return specSize;
            default:
                return desiredSize;
        }
    }

    private void initVideoView() {
        this.mVideoWidth = 0;
        this.mVideoHeight = 0;
        getHolder().addCallback(this.mSHCallback);
        getHolder().setType(3);
        setFocusable(true);
        setFocusableInTouchMode(true);
        requestFocus();
        this.mCurrentState = 0;
        this.mTargetState = 0;
    }

    public void setVideoPath(String path) {
        setVideoURI(Uri.parse(path));
    }

    public void setVideoPath(FileDescriptor fd) {
        this.fd = fd;
        this.mSeekWhenPrepared = 0;
        openVideo();
        requestLayout();
        invalidate();
    }

    public void setVideoURI(Uri uri) {
        this.mUri = uri;
        this.mSeekWhenPrepared = 0;
        openVideo();
        requestLayout();
        invalidate();
    }

    public void stopPlayback() {
        if (this.mMediaPlayer != null) {
            this.mMediaPlayer.stop();
            this.mMediaPlayer.release();
            this.mMediaPlayer = null;
            this.mCurrentState = 0;
            this.mTargetState = 0;
        }
    }

    Activity activity() {
        return AdColony.activity();
    }

    private void openVideo() {
        if ((this.mUri != null || this.fd != null) && this.mSurfaceHolder != null) {
            Intent i = new Intent("com.android.music.musicservicecommand");
            i.putExtra("command", "pause");
            activity().sendBroadcast(i);
            release(false);
            try {
                this.mMediaPlayer = new MediaPlayer();
                this.mMediaPlayer.setOnPreparedListener(this.mPreparedListener);
                this.mMediaPlayer.setOnVideoSizeChangedListener(this.mSizeChangedListener);
                this.mDuration = -1;
                this.mMediaPlayer.setOnCompletionListener(this.mCompletionListener);
                this.mMediaPlayer.setOnErrorListener(this.mErrorListener);
                this.mMediaPlayer.setOnBufferingUpdateListener(this.mBufferingUpdateListener);
                this.mCurrentBufferPercentage = 0;
                if (this.mUri != null) {
                    this.mMediaPlayer.setDataSource(activity(), this.mUri);
                } else {
                    this.mMediaPlayer.setDataSource(this.fd);
                }
                this.mMediaPlayer.setDisplay(this.mSurfaceHolder);
                this.mMediaPlayer.setAudioStreamType(3);
                this.mMediaPlayer.setScreenOnWhilePlaying(true);
                this.mMediaPlayer.prepareAsync();
                this.mCurrentState = 1;
                attachMediaController();
            } catch (IOException ex) {
                if (this.mUri != null) {
                    Log.w(this.TAG, "Unable to open content: " + this.mUri, ex);
                } else {
                    Log.w(this.TAG, "Unable to open content");
                }
                this.mCurrentState = -1;
                this.mTargetState = -1;
                this.mErrorListener.onError(this.mMediaPlayer, 1, 0);
            } catch (IllegalArgumentException ex2) {
                if (this.mUri != null) {
                    Log.w(this.TAG, "Unable to open content: " + this.mUri, ex2);
                } else {
                    Log.w(this.TAG, "Unable to open content");
                }
                this.mCurrentState = -1;
                this.mTargetState = -1;
                this.mErrorListener.onError(this.mMediaPlayer, 1, 0);
            }
        }
    }

    public void setMediaController(MediaController controller) {
        if (this.mMediaController != null) {
            this.mMediaController.hide();
        }
        this.mMediaController = controller;
        attachMediaController();
    }

    private void attachMediaController() {
        if (this.mMediaPlayer != null && this.mMediaController != null) {
            this.mMediaController.setMediaPlayer(this);
            View anchorView = getParent() instanceof View ? (View) getParent() : this;
            this.mMediaController.setAnchorView(anchorView);
            this.mMediaController.setEnabled(isInPlaybackState());
        }
    }

    public void setOnPreparedListener(MediaPlayer.OnPreparedListener l) {
        this.mOnPreparedListener = l;
    }

    public void setOnCompletionListener(MediaPlayer.OnCompletionListener l) {
        this.mOnCompletionListener = l;
    }

    public void setOnErrorListener(MediaPlayer.OnErrorListener l) {
        this.mOnErrorListener = l;
    }

    private void release(boolean cleartargetstate) {
        if (this.mMediaPlayer != null) {
            this.mMediaPlayer.reset();
            this.mMediaPlayer.release();
            this.mMediaPlayer = null;
            this.mCurrentState = 0;
            if (cleartargetstate) {
                this.mTargetState = 0;
            }
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent ev) {
        if (isInPlaybackState() && this.mMediaController != null) {
            toggleMediaControlsVisiblity();
            return false;
        }
        return false;
    }

    @Override
    public boolean onTrackballEvent(MotionEvent ev) {
        if (isInPlaybackState() && this.mMediaController != null) {
            toggleMediaControlsVisiblity();
            return false;
        }
        return false;
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        boolean isKeyCodeSupported = (keyCode == 4 || keyCode == 24 || keyCode == 25 || keyCode == 82 || keyCode == 5 || keyCode == 6) ? false : true;
        if (isInPlaybackState() && isKeyCodeSupported && this.mMediaController != null) {
            if (keyCode == 79 || keyCode == 85) {
                if (this.mMediaPlayer.isPlaying()) {
                    pause();
                    this.mMediaController.show();
                    return true;
                }
                start();
                this.mMediaController.hide();
                return true;
            }
            if (keyCode == 86 && this.mMediaPlayer.isPlaying()) {
                pause();
                this.mMediaController.show();
            } else {
                toggleMediaControlsVisiblity();
            }
        }
        return super.onKeyDown(keyCode, event);
    }

    private void toggleMediaControlsVisiblity() {
        if (this.mMediaController.isShowing()) {
            this.mMediaController.hide();
        } else {
            this.mMediaController.show();
        }
    }

    @Override
    public void start() {
        if (isInPlaybackState()) {
            this.mMediaPlayer.start();
            this.mCurrentState = 3;
        }
        this.mTargetState = 3;
    }

    @Override
    public void pause() {
        if (isInPlaybackState() && this.mMediaPlayer.isPlaying()) {
            this.mMediaPlayer.pause();
            this.mCurrentState = 4;
        }
        this.mTargetState = 4;
    }

    public void suspend() {
        if (isInPlaybackState()) {
            this.mMediaPlayer.stop();
            this.mStateWhenSuspended = this.mCurrentState;
            this.mCurrentState = 6;
            this.mTargetState = 6;
        }
    }

    public void resume() {
        if (this.mSurfaceHolder == null && this.mCurrentState == 6) {
            this.mTargetState = 7;
            return;
        }
        if (this.mMediaPlayer != null && this.mCurrentState == 6) {
            this.mMediaPlayer.start();
            this.mCurrentState = this.mStateWhenSuspended;
            this.mTargetState = this.mStateWhenSuspended;
        } else if (this.mCurrentState == 8) {
            openVideo();
        }
    }

    @Override
    public int getDuration() {
        if (isInPlaybackState()) {
            if (this.mDuration > 0) {
                return this.mDuration;
            }
            this.mDuration = this.mMediaPlayer.getDuration();
            return this.mDuration;
        }
        this.mDuration = -1;
        return this.mDuration;
    }

    @Override
    public int getCurrentPosition() {
        if (isInPlaybackState()) {
            return this.mMediaPlayer.getCurrentPosition();
        }
        return 0;
    }

    @Override
    public void seekTo(int msec) {
        if (isInPlaybackState()) {
            this.mMediaPlayer.seekTo(msec);
            this.mSeekWhenPrepared = 0;
        } else {
            this.mSeekWhenPrepared = msec;
        }
    }

    @Override
    public boolean isPlaying() {
        return isInPlaybackState() && this.mMediaPlayer.isPlaying();
    }

    @Override
    public int getBufferPercentage() {
        if (this.mMediaPlayer != null) {
            return this.mCurrentBufferPercentage;
        }
        return 0;
    }

    private boolean isInPlaybackState() {
        return (this.mMediaPlayer == null || this.mCurrentState == -1 || this.mCurrentState == 0 || this.mCurrentState == 1) ? false : true;
    }

    @Override
    public boolean canPause() {
        return this.mCanPause;
    }

    @Override
    public boolean canSeekBackward() {
        return this.mCanSeekBack;
    }

    @Override
    public boolean canSeekForward() {
        return this.mCanSeekForward;
    }
}
