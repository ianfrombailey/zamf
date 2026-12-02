package com.amazon.ags.api.leaderboards;

public interface LeaderboardPercentileItem {
    int getPercentile();

    String getPlayerAlias();

    long getPlayerScore();
}
