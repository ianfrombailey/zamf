package com.amazon.ags.client.leaderboards;

import com.amazon.ags.api.ErrorCode;
import com.amazon.ags.api.leaderboards.GetLeaderboardPercentilesResponse;
import com.amazon.ags.api.leaderboards.Leaderboard;
import com.amazon.ags.api.leaderboards.LeaderboardPercentileItem;
import com.amazon.ags.client.RequestResponseImp;
import java.util.List;

public class GetLeaderboardPercentilesResponseImp extends RequestResponseImp implements GetLeaderboardPercentilesResponse {
    private final Leaderboard leaderboard;
    private final List<LeaderboardPercentileItem> percentileList;
    private final int userIndex;

    public GetLeaderboardPercentilesResponseImp(Leaderboard leaderboard, List<LeaderboardPercentileItem> percentileList, int userIndex, int responseCode) {
        super(responseCode);
        this.userIndex = userIndex;
        this.leaderboard = leaderboard;
        this.percentileList = percentileList;
    }

    public GetLeaderboardPercentilesResponseImp(int responseCode, ErrorCode error) {
        super(responseCode, error);
        this.userIndex = -1;
        this.leaderboard = null;
        this.percentileList = null;
    }

    @Override
    public int getUserIndex() {
        return this.userIndex;
    }

    @Override
    public Leaderboard getLeaderboard() {
        return this.leaderboard;
    }

    @Override
    public List<LeaderboardPercentileItem> getPercentileList() {
        return this.percentileList;
    }
}
