package com.google.android.gms.games;

import android.content.Context;
import android.content.Intent;
import com.google.android.gms.common.GooglePlayServicesClient;

// compile-only stub of the older play services GamesClient (see GooglePlayServicesClient here).
public final class GamesClient implements GooglePlayServicesClient {
    public GamesClient(Context context, GooglePlayServicesClient.ConnectionCallbacks connectedListener,
        GooglePlayServicesClient.OnConnectionFailedListener connectionFailedListener) {
    }

    public void connect() {
    }

    public Intent getAchievementsIntent() {
        throw new RuntimeException("stub");
    }

    public Intent getAllLeaderboardsIntent() {
        throw new RuntimeException("stub");
    }
}
