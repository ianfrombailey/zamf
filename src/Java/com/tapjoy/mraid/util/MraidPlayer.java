package com.tapjoy.mraid.util;

import android.content.Context;
import android.media.AudioManager;
import android.media.MediaPlayer;
import android.net.Uri;
import android.view.ViewGroup;
import android.widget.ImageButton;
import android.widget.MediaController;
import android.widget.RelativeLayout;
import android.widget.TextView;
import android.widget.VideoView;
import com.tapjoy.TapjoyLog;
import com.tapjoy.mraid.controller.Abstract;
import com.tapjoy.mraid.listener.Player;

public class MraidPlayer extends VideoView implements MediaPlayer.OnCompletionListener, MediaPlayer.OnErrorListener, MediaPlayer.OnPreparedListener {
    private AudioManager aManager;
    private ImageButton closeImageButton;
    private String contentURL;
    private boolean isReleased;
    private Player listener;
    private int mutedVolume;
    private Abstract.PlayerProperties playProperties;
    private RelativeLayout transientLayout;
    private static String transientText = "Loading. Please Wait..";
    private static String TAG = "MRAID Player";

    public MraidPlayer(Context context) {
        super(context);
        this.aManager = (AudioManager) getContext().getSystemService(Context.AUDIO_SERVICE);
    }

    public void setPlayData(Abstract.PlayerProperties properties, String url) {
        this.isReleased = false;
        this.playProperties = properties;
        this.contentURL = url;
    }

    public void playAudio() {
        loadContent();
    }

    public ImageButton getCloseImageButton() {
        return this.closeImageButton;
    }

    void displayControl() {
        if (this.playProperties.showControl()) {
            MediaController ctrl = new MediaController(getContext());
            setMediaController(ctrl);
            ctrl.setAnchorView(this);
        }
    }

    void loadContent() {
        this.contentURL = this.contentURL.trim();
        this.contentURL = Utils.convert(this.contentURL);
        if (this.contentURL == null && this.listener != null) {
            removeView();
            this.listener.onError();
        } else {
            setVideoURI(Uri.parse(this.contentURL));
            TapjoyLog.d("player", Uri.parse(this.contentURL).toString());
            displayControl();
            startContent();
        }
    }

    void startContent() {
        setOnCompletionListener(this);
        setOnErrorListener(this);
        setOnPreparedListener(this);
        if (!this.playProperties.inline) {
            addTransientMessage();
        }
        if (this.playProperties.isAutoPlay()) {
            start();
        }
    }

    public void playVideo() {
        if (this.playProperties.doMute()) {
            this.mutedVolume = this.aManager.getStreamVolume(3);
            this.aManager.setStreamVolume(3, 0, 4);
        }
        loadContent();
    }

    void unMute() {
        this.aManager.setStreamVolume(3, this.mutedVolume, 4);
    }

    public void setListener(Player listener) {
        this.listener = listener;
    }

    @Override
    public void onCompletion(MediaPlayer mp) {
        if (this.playProperties.doLoop()) {
            start();
        } else if (this.playProperties.exitOnComplete() || this.playProperties.inline) {
            releasePlayer();
        }
    }

    @Override
    public boolean onError(MediaPlayer mp, int what, int extra) {
        TapjoyLog.i(TAG, "Player error : " + what);
        clearTransientMessage();
        removeView();
        if (this.listener != null) {
            this.listener.onError();
            return false;
        }
        return false;
    }

    @Override
    public void onPrepared(MediaPlayer mp) {
        clearTransientMessage();
        if (this.listener != null) {
            this.listener.onPrepared();
        }
    }

    void removeView() {
        ViewGroup parent = (ViewGroup) getParent();
        if (parent != null) {
            parent.removeAllViews();
        }
    }

    public void releasePlayer() {
        if (!this.isReleased) {
            this.isReleased = true;
            stopPlayback();
            removeView();
            if (this.playProperties != null && this.playProperties.doMute()) {
                unMute();
            }
            if (this.listener != null) {
                this.listener.onComplete();
            }
        }
    }

    void addTransientMessage() {
        if (!this.playProperties.inline) {
            this.transientLayout = new RelativeLayout(getContext());
            this.transientLayout.setLayoutParams(getLayoutParams());
            TextView transientView = new TextView(getContext());
            transientView.setText(transientText);
            transientView.setTextColor(-1);
            RelativeLayout.LayoutParams msgparams = new RelativeLayout.LayoutParams(-2, -2);
            msgparams.addRule(13);
            this.transientLayout.addView(transientView, msgparams);
            ViewGroup parent = (ViewGroup) getParent();
            parent.addView(this.transientLayout);
        }
    }

    void clearTransientMessage() {
        if (this.transientLayout != null) {
            ViewGroup parent = (ViewGroup) getParent();
            parent.removeView(this.transientLayout);
        }
    }
}
