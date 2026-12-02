package com.google.android.gms.common;

// compile-only stub of the older play services api that com/glu/plugin/GoogleGamesServicesGlu was built against
// (the apk carries a newer one, so that class can't link at run time). only that file compiles against it.
public interface GooglePlayServicesClient {
    void connect();

    public interface ConnectionCallbacks {
        void onConnected();

        void onDisconnected();
    }

    public interface OnConnectionFailedListener {
        void onConnectionFailed(ConnectionResult result);
    }
}
