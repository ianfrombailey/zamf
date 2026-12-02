package com.glu.plugin;

import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.games.GamesClient;
import com.unity3d.player.UnityPlayer;

public class GoogleGamesServicesGlu implements GooglePlayServicesClient.ConnectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener {
    private static GamesClient mGamesClient = null;
    private static String unityGameObject;
    final int RC_RESOLVE = 5000;
    final int RC_UNUSED = 5001;

    public void Init(String gameObjectName) {
        unityGameObject = gameObjectName;
        mGamesClient = new GamesClient(UnityPlayer.currentActivity, this, this);
        mGamesClient.connect();
    }

    public void onConnected() {
        if (UnityPlayer.currentActivity != null && unityGameObject != null) {
            UnityPlayer.UnitySendMessage(unityGameObject, "onConnectedToGGS", "");
        }
    }

    @Override
    public void onDisconnected() {
        if (UnityPlayer.currentActivity != null && unityGameObject != null) {
            UnityPlayer.UnitySendMessage(unityGameObject, "onDisconnectedToGGS", "");
        }
    }

    @Override
    public void onConnectionFailed(ConnectionResult result) {
        if (UnityPlayer.currentActivity != null && unityGameObject != null) {
            UnityPlayer.UnitySendMessage(unityGameObject, "onConnectionFailedToGGS", "");
        }
    }

    public void onShowAchievementsRequested() {
        if (mGamesClient != null) {
            mGamesClient.getAchievementsIntent();
        }
    }

    public void onShowLeaderboardsRequested() {
        if (mGamesClient != null) {
            mGamesClient.getAllLeaderboardsIntent();
        }
    }
}
