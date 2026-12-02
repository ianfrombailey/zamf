package com.amazon.ags.client.leaderboards;

import android.util.Log;
import com.amazon.ags.api.leaderboards.Score;
import com.amazon.ags.api.profiles.Player;

public class ScoreImp implements Score {
    private static final String FEATURE_NAME = "LB";
    private static final String TAG = "LB_" + ScoreImp.class.getSimpleName();
    private String leaderboard;
    private Player player;
    private int rank;
    private long scoreValue;

    public ScoreImp(long scoreValue, Player player, int rank, String leaderboard) {
        Log.d(TAG, "Creating score with score value " + scoreValue + " player " + player + " rank " + rank + " leaderboard " + leaderboard);
        this.scoreValue = scoreValue;
        this.player = player;
        this.rank = rank;
        this.leaderboard = leaderboard;
    }

    @Override
    public final Player getPlayer() {
        return this.player;
    }

    @Override
    public final long getScoreValue() {
        return this.scoreValue;
    }

    @Override
    public final String getScoreString() {
        return Long.toString(this.scoreValue);
    }

    @Override
    public final int getRank() {
        return this.rank;
    }

    @Override
    public final String getLeaderboard() {
        return this.leaderboard;
    }
}
