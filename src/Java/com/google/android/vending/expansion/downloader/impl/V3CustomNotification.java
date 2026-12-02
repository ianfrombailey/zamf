package com.google.android.vending.expansion.downloader.impl;

import android.app.Notification;
import android.app.PendingIntent;
import android.content.Context;
import android.content.res.Resources;
import android.widget.RemoteViews;
import com.google.android.vending.expansion.downloader.Helpers;

public class V3CustomNotification implements DownloadNotification.ICustomNotification {
    int mIcon;
    CharSequence mPausedText;
    PendingIntent mPendingIntent;
    CharSequence mTicker;
    long mTimeRemaining;
    CharSequence mTitle;
    long mTotalBytes = -1;
    long mCurrentBytes = -1;
    Notification mNotification = new Notification();

    @Override
    public void setIcon(int icon) {
        this.mIcon = icon;
    }

    @Override
    public void setTitle(CharSequence title) {
        this.mTitle = title;
    }

    @Override
    public void setPausedText(CharSequence pausedText) {
        this.mPausedText = pausedText;
    }

    @Override
    public void setTotalBytes(long totalBytes) {
        this.mTotalBytes = totalBytes;
    }

    @Override
    public void setCurrentBytes(long currentBytes) {
        this.mCurrentBytes = currentBytes;
    }

    @Override
    public Notification updateNotification(Context c) {
        Notification n = this.mNotification;
        boolean hasPausedText = this.mPausedText != null;
        n.icon = this.mIcon;
        n.flags |= 2;
        Resources resources = c.getApplicationContext().getResources();
        RemoteViews expandedView = new RemoteViews(c.getPackageName(), resources.getIdentifier("layout/status_bar_ongoing_event_progress_bar", null, c.getApplicationContext().getPackageName()));
        if (hasPausedText) {
            expandedView.setViewVisibility(resources.getIdentifier("id/progress_bar_frame", null, c.getApplicationContext().getPackageName()), 8);
            expandedView.setViewVisibility(resources.getIdentifier("id/description", null, c.getApplicationContext().getPackageName()), 8);
            expandedView.setTextViewText(resources.getIdentifier("id/paused_text", null, c.getApplicationContext().getPackageName()), this.mPausedText);
            expandedView.setViewVisibility(resources.getIdentifier("id/time_remaining", null, c.getApplicationContext().getPackageName()), 8);
        } else {
            expandedView.setTextViewText(resources.getIdentifier("id/title", null, c.getApplicationContext().getPackageName()), this.mTitle);
            expandedView.setViewVisibility(resources.getIdentifier("id/description", null, c.getApplicationContext().getPackageName()), 0);
            expandedView.setTextViewText(resources.getIdentifier("id/description", null, c.getApplicationContext().getPackageName()), Helpers.getDownloadProgressString(this.mCurrentBytes, this.mTotalBytes));
            expandedView.setViewVisibility(resources.getIdentifier("id/progress_bar_frame", null, c.getApplicationContext().getPackageName()), 0);
            expandedView.setViewVisibility(resources.getIdentifier("id/paused_text", null, c.getApplicationContext().getPackageName()), 8);
            expandedView.setProgressBar(resources.getIdentifier("id/progress_bar", null, c.getApplicationContext().getPackageName()), (int) (this.mTotalBytes >> 8), (int) (this.mCurrentBytes >> 8), this.mTotalBytes <= 0);
            expandedView.setViewVisibility(resources.getIdentifier("id/time_remaining", null, c.getApplicationContext().getPackageName()), 0);
            expandedView.setTextViewText(resources.getIdentifier("id/time_remaining", null, c.getApplicationContext().getPackageName()), c.getString(resources.getIdentifier("string/time_remaining_notification", null, c.getApplicationContext().getPackageName()), Helpers.getTimeRemaining(this.mTimeRemaining)));
        }
        expandedView.setTextViewText(resources.getIdentifier("id/progress_text", null, c.getApplicationContext().getPackageName()), Helpers.getDownloadProgressPercent(this.mCurrentBytes, this.mTotalBytes));
        expandedView.setImageViewResource(resources.getIdentifier("id/appIcon", null, c.getApplicationContext().getPackageName()), this.mIcon);
        n.contentView = expandedView;
        n.contentIntent = this.mPendingIntent;
        return n;
    }

    @Override
    public void setPendingIntent(PendingIntent contentIntent) {
        this.mPendingIntent = contentIntent;
    }

    @Override
    public void setTicker(CharSequence ticker) {
        this.mTicker = ticker;
    }

    @Override
    public void setTimeRemaining(long timeRemaining) {
        this.mTimeRemaining = timeRemaining;
    }
}
