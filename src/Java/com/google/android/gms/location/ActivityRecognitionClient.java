package com.google.android.gms.location;

import android.app.PendingIntent;
import android.content.Context;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.internal.ce;

public class ActivityRecognitionClient implements GooglePlayServicesClient {
    private final ce em;

    public ActivityRecognitionClient(Context context, GooglePlayServicesClient.ConnectionCallbacks connectedListener, GooglePlayServicesClient.OnConnectionFailedListener connectionFailedListener) {
        this.em = new ce(context, connectedListener, connectionFailedListener, "activity_recognition");
    }

    @Override
    public void connect() {
        this.em.connect();
    }

    @Override
    public void disconnect() {
        this.em.disconnect();
    }

    @Override
    public boolean isConnected() {
        return this.em.isConnected();
    }

    @Override
    public boolean isConnecting() {
        return this.em.isConnecting();
    }

    @Override
    public boolean isConnectionCallbacksRegistered(GooglePlayServicesClient.ConnectionCallbacks listener) {
        return this.em.isConnectionCallbacksRegistered(listener);
    }

    @Override
    public boolean isConnectionFailedListenerRegistered(GooglePlayServicesClient.OnConnectionFailedListener listener) {
        return this.em.isConnectionFailedListenerRegistered(listener);
    }

    @Override
    public void registerConnectionCallbacks(GooglePlayServicesClient.ConnectionCallbacks listener) {
        this.em.registerConnectionCallbacks(listener);
    }

    @Override
    public void registerConnectionFailedListener(GooglePlayServicesClient.OnConnectionFailedListener listener) {
        this.em.registerConnectionFailedListener(listener);
    }

    public void removeActivityUpdates(PendingIntent callbackIntent) {
        this.em.removeActivityUpdates(callbackIntent);
    }

    public void requestActivityUpdates(long detectionIntervalMillis, PendingIntent callbackIntent) {
        this.em.requestActivityUpdates(detectionIntervalMillis, callbackIntent);
    }

    @Override
    public void unregisterConnectionCallbacks(GooglePlayServicesClient.ConnectionCallbacks listener) {
        this.em.unregisterConnectionCallbacks(listener);
    }

    @Override
    public void unregisterConnectionFailedListener(GooglePlayServicesClient.OnConnectionFailedListener listener) {
        this.em.unregisterConnectionFailedListener(listener);
    }
}
