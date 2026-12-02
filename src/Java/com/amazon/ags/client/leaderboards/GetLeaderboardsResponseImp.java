package com.amazon.ags.client.leaderboards;

import com.amazon.ags.api.ErrorCode;
import com.amazon.ags.api.leaderboards.GetLeaderboardsResponse;
import com.amazon.ags.api.leaderboards.Leaderboard;
import com.amazon.ags.client.RequestResponseImp;
import java.util.List;

public class GetLeaderboardsResponseImp extends RequestResponseImp implements GetLeaderboardsResponse {
    private final List<Leaderboard> leaderboards;
    private final int numLeaderboards;

    public GetLeaderboardsResponseImp(List<Leaderboard> leaderboards, int responseCode) {
        super(responseCode);
        this.leaderboards = leaderboards;
        this.numLeaderboards = leaderboards.size();
    }

    public GetLeaderboardsResponseImp(int responseCode, ErrorCode error) {
        super(responseCode, error);
        this.numLeaderboards = 0;
        this.leaderboards = null;
    }

    @Override
    public final int getNumLeaderboards() {
        return this.numLeaderboards;
    }

    @Override
    public final List<Leaderboard> getLeaderboards() {
        return this.leaderboards;
    }

    @Override
    public final int getEventType() {
        return 9;
    }

    @Override
    public final String toString() {
        String text = super.toString();
        return text + "\n numLeaderboards: " + this.numLeaderboards;
    }
}
