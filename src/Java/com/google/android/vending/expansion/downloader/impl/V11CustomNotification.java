package com.google.android.vending.expansion.downloader.impl;

import android.R;
import android.app.Notification;
import android.app.PendingIntent;
import android.content.Context;
import com.google.android.vending.expansion.downloader.Helpers;

public class V11CustomNotification implements DownloadNotification.ICustomNotification {
    int mIcon;
    CharSequence mPausedText;
    PendingIntent mPendingIntent;
    CharSequence mTicker;
    long mTimeRemaining;
    CharSequence mTitle;
    long mTotalKB = -1;
    long mCurrentKB = -1;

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
        this.mTotalKB = totalBytes;
    }

    @Override
    public void setCurrentBytes(long currentBytes) {
        this.mCurrentKB = currentBytes;
    }

    @Override
    public Notification updateNotification(Context c) {
        Notification.Builder builder = new Notification.Builder(c);
        boolean hasPausedText = this.mPausedText != null;
        if (hasPausedText) {
            builder.setContentTitle(this.mPausedText);
            builder.setContentText(null);
            builder.setContentInfo("");
        } else {
            builder.setContentTitle(this.mTitle);
            if (this.mTotalKB > 0 && -1 != this.mCurrentKB) {
                builder.setProgress((int) (this.mTotalKB >> 8), (int) (this.mCurrentKB >> 8), false);
            } else {
                builder.setProgress(0, 0, true);
            }
            builder.setContentText(Helpers.getDownloadProgressString(this.mCurrentKB, this.mTotalKB));
            builder.setContentInfo(c.getString(c.getApplicationContext().getResources().getIdentifier("string/time_remaining_notification", null, c.getPackageName()), Helpers.getTimeRemaining(this.mTimeRemaining)));
        }
        if (this.mIcon != 0) {
            builder.setSmallIcon(this.mIcon);
        } else {
            int iconResource = R.drawable.stat_sys_download;
            if (hasPausedText) {
                iconResource = R.drawable.stat_sys_warning;
            }
            builder.setSmallIcon(iconResource);
        }
        builder.setOngoing(true);
        builder.setTicker(this.mTicker);
        builder.setContentIntent(this.mPendingIntent);
        return builder.getNotification();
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
