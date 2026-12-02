package com.glu.plugins.asocial;

import com.google.android.gms.games.leaderboard.Leaderboard;
import com.google.android.gms.games.leaderboard.LeaderboardScore;

public class RetrievedLeaderboard {
    String mLeaderboardDisplayName;
    String mLeaderboardID;
    String mLeaderboardRank;
    String mLeaderboardScore;
    int mLeaderboardSortOrder;
    String mPlayerDisplayName;
    String mPlayerID;

    RetrievedLeaderboard(String leaderboardID, Leaderboard leaderboard, LeaderboardScore leaderboardScore) {
        this.mLeaderboardID = leaderboardID;
        this.mLeaderboardDisplayName = leaderboard.getDisplayName();
        this.mLeaderboardSortOrder = leaderboard.getScoreOrder();
        this.mLeaderboardScore = leaderboardScore.getDisplayScore();
        this.mLeaderboardRank = leaderboardScore.getDisplayRank();
        this.mPlayerDisplayName = leaderboardScore.getScoreHolder().getDisplayName();
        this.mPlayerID = leaderboardScore.getScoreHolder().getPlayerId();
    }
}
