package com.amazon.ags.client.leaderboards;

import com.amazon.ags.api.ErrorCode;
import com.amazon.ags.api.leaderboards.GetScoresResponse;
import com.amazon.ags.api.leaderboards.Score;
import com.amazon.ags.client.RequestResponseImp;
import com.amazon.ags.constants.ScoreFormat;
import java.util.Arrays;
import java.util.List;

public class GetScoresResponseImp extends RequestResponseImp implements GetScoresResponse {
    private String displayText;
    private String leaderboardId;
    private String leaderboardName;
    private int numScores;
    private ScoreFormat scoreFormat;
    private List<Score> scores;

    public GetScoresResponseImp(Score[] scores, String displayText, ScoreFormat scoreFormat, String name, String uniqueId, int responseCode) {
        super(responseCode);
        this.scores = Arrays.asList(scores);
        this.numScores = this.scores.size();
        this.displayText = displayText;
        this.scoreFormat = scoreFormat;
        this.leaderboardName = name;
        this.leaderboardId = uniqueId;
    }

    public GetScoresResponseImp(int responseCode, ErrorCode errorCode) {
        super(responseCode, errorCode);
        this.scores = null;
        this.numScores = 0;
    }

    @Override
    public final List<Score> getScores() {
        return this.scores;
    }

    @Override
    public final int getNumScores() {
        return this.numScores;
    }

    @Override
    public final String getDisplayText() {
        return this.displayText;
    }

    @Override
    public final ScoreFormat getScoreFormat() {
        return this.scoreFormat;
    }

    @Override
    public final String getLeaderboardName() {
        return this.leaderboardName;
    }

    @Override
    public final String getLeaderboardId() {
        return this.leaderboardId;
    }

    @Override
    public final int getEventType() {
        return 7;
    }

    @Override
    public final String toString() {
        String text = super.toString();
        return ((((text + "\n numScores: " + this.numScores) + "\n displayText: " + this.displayText) + "\n dataFormat: " + this.scoreFormat) + "\n leaderboardName: " + this.leaderboardName) + "\n leaderboardID: " + this.leaderboardId;
    }
}
