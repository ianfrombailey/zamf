package com.google.android.gms.games.leaderboard;

import com.google.android.gms.internal.bq;
import com.google.android.gms.internal.k;
import com.google.android.gms.internal.w;
import com.google.android.gms.internal.x;
import java.util.HashMap;

public final class SubmitScoreResult {
    private static final String[] dB = {"leaderboardId", "playerId", "timeSpan", "hasResult", "rawScore", "formattedScore", "newBest"};
    private String cw;
    private String dC;
    private HashMap<Integer, Result> dD;
    private int p;

    public static final class Result {
        public final String formattedScore;
        public final boolean newBest;
        public final long rawScore;

        public Result(long rawScore, String formattedScore, boolean newBest) {
            this.rawScore = rawScore;
            this.formattedScore = formattedScore;
            this.newBest = newBest;
        }

        public String toString() {
            return w.c(this).a("RawScore", Long.valueOf(this.rawScore)).a("FormattedScore", this.formattedScore).a("NewBest", Boolean.valueOf(this.newBest)).toString();
        }
    }

    public SubmitScoreResult(int statusCode, String leaderboardId, String playerId) {
        this(statusCode, leaderboardId, playerId, new HashMap());
    }

    public SubmitScoreResult(int statusCode, String leaderboardId, String playerId, HashMap<Integer, Result> results) {
        this.p = statusCode;
        this.dC = leaderboardId;
        this.cw = playerId;
        this.dD = results;
    }

    public SubmitScoreResult(k dataHolder) {
        this.p = dataHolder.getStatusCode();
        this.dD = new HashMap<>();
        int count = dataHolder.getCount();
        x.c(count == 3);
        for (int i = 0; i < count; i++) {
            int iD = dataHolder.d(i);
            if (i == 0) {
                this.dC = dataHolder.c("leaderboardId", i, iD);
                this.cw = dataHolder.c("playerId", i, iD);
            }
            if (dataHolder.d("hasResult", i, iD)) {
                a(new Result(dataHolder.a("rawScore", i, iD), dataHolder.c("formattedScore", i, iD), dataHolder.d("newBest", i, iD)), dataHolder.b("timeSpan", i, iD));
            }
        }
    }

    private void a(Result result, int i) {
        this.dD.put(Integer.valueOf(i), result);
    }

    public String getLeaderboardId() {
        return this.dC;
    }

    public String getPlayerId() {
        return this.cw;
    }

    public Result getScoreResult(int timeSpan) {
        return this.dD.get(Integer.valueOf(timeSpan));
    }

    public int getStatusCode() {
        return this.p;
    }

    public String toString() {
        w.a aVarA = w.c(this).a("PlayerId", this.cw).a("StatusCode", Integer.valueOf(this.p));
        int i = 0;
        while (true) {
            int i2 = i;
            if (i2 >= 3) {
                return aVarA.toString();
            }
            Result result = this.dD.get(Integer.valueOf(i2));
            aVarA.a("TimesSpan", bq.B(i2));
            aVarA.a("Result", result == null ? "null" : result.toString());
            i = i2 + 1;
        }
    }
}
