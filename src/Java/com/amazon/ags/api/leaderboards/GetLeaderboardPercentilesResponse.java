package com.amazon.ags.api.leaderboards;

import com.amazon.ags.api.RequestResponse;
import java.util.List;

public interface GetLeaderboardPercentilesResponse extends RequestResponse {
    Leaderboard getLeaderboard();

    List<LeaderboardPercentileItem> getPercentileList();

    int getUserIndex();
}
