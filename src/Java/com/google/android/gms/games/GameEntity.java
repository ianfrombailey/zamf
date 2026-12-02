package com.google.android.gms.games;

import android.database.CharArrayBuffer;
import android.net.Uri;
import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ax;
import com.google.android.gms.internal.w;

public final class GameEntity implements Game {
    public static final Parcelable.Creator<GameEntity> CREATOR = new Parcelable.Creator() {
        @Override
        public Object createFromParcel(Parcel x0) {
            return n(x0);
        }

        public GameEntity n(Parcel parcel) {
            String string = parcel.readString();
            String string2 = parcel.readString();
            String string3 = parcel.readString();
            String string4 = parcel.readString();
            String string5 = parcel.readString();
            String string6 = parcel.readString();
            String string7 = parcel.readString();
            Uri uri = string7 == null ? null : Uri.parse(string7);
            String string8 = parcel.readString();
            Uri uri2 = string8 == null ? null : Uri.parse(string8);
            String string9 = parcel.readString();
            return new GameEntity(string, string2, string3, string4, string5, string6, uri, uri2, string9 == null ? null : Uri.parse(string9), parcel.readInt() > 0, parcel.readInt() > 0, parcel.readString(), parcel.readInt(), parcel.readInt(), parcel.readInt());
        }

        @Override
        public Object[] newArray(int x0) {
            return v(x0);
        }

        public GameEntity[] v(int i) {
            return new GameEntity[i];
        }
    };
    private final String bm;
    private final String ce;
    private final String cf;
    private final String cg;
    private final String ch;
    private final String ci;
    private final Uri cj;
    private final Uri ck;
    private final Uri cl;
    private final boolean cm;
    private final boolean cn;
    private final String co;
    private final int cp;
    private final int cq;
    private final int cr;

    public GameEntity(Game game) {
        this.ce = game.getApplicationId();
        this.cf = game.getPrimaryCategory();
        this.cg = game.getSecondaryCategory();
        this.ch = game.getDescription();
        this.ci = game.getDeveloperName();
        this.bm = game.getDisplayName();
        this.cj = game.getIconImageUri();
        this.ck = game.getHiResImageUri();
        this.cl = game.getFeaturedImageUri();
        this.cm = game.isPlayEnabledGame();
        this.cn = game.isInstanceInstalled();
        this.co = game.getInstancePackageName();
        this.cp = game.getGameplayAclStatus();
        this.cq = game.getAchievementTotalCount();
        this.cr = game.getLeaderboardCount();
    }

    private GameEntity(String applicationId, String displayName, String primaryCategory, String secondaryCategory, String description, String developerName, Uri iconImageUri, Uri hiResImageUri, Uri featuredImageUri, boolean playEnabledGame, boolean instanceInstalled, String instancePackageName, int gameplayAclStatus, int achievementTotalCount, int leaderboardCount) {
        this.ce = applicationId;
        this.bm = displayName;
        this.cf = primaryCategory;
        this.cg = secondaryCategory;
        this.ch = description;
        this.ci = developerName;
        this.cj = iconImageUri;
        this.ck = hiResImageUri;
        this.cl = featuredImageUri;
        this.cm = playEnabledGame;
        this.cn = instanceInstalled;
        this.co = instancePackageName;
        this.cp = gameplayAclStatus;
        this.cq = achievementTotalCount;
        this.cr = leaderboardCount;
    }

    public static int a(Game game) {
        return w.hashCode(game.getApplicationId(), game.getDisplayName(), game.getPrimaryCategory(), game.getSecondaryCategory(), game.getDescription(), game.getDeveloperName(), game.getIconImageUri(), game.getHiResImageUri(), game.getFeaturedImageUri(), Boolean.valueOf(game.isPlayEnabledGame()), Boolean.valueOf(game.isInstanceInstalled()), game.getInstancePackageName(), Integer.valueOf(game.getGameplayAclStatus()), Integer.valueOf(game.getAchievementTotalCount()), Integer.valueOf(game.getLeaderboardCount()));
    }

    public static boolean a(Game game, Object obj) {
        if (!(obj instanceof Game)) {
            return false;
        }
        if (game == obj) {
            return true;
        }
        Game game2 = (Game) obj;
        return w.a(game2.getApplicationId(), game.getApplicationId()) && w.a(game2.getDisplayName(), game.getDisplayName()) && w.a(game2.getPrimaryCategory(), game.getPrimaryCategory()) && w.a(game2.getSecondaryCategory(), game.getSecondaryCategory()) && w.a(game2.getDescription(), game.getDescription()) && w.a(game2.getDeveloperName(), game.getDeveloperName()) && w.a(game2.getIconImageUri(), game.getIconImageUri()) && w.a(game2.getHiResImageUri(), game.getHiResImageUri()) && w.a(game2.getFeaturedImageUri(), game.getFeaturedImageUri()) && w.a(Boolean.valueOf(game2.isPlayEnabledGame()), Boolean.valueOf(game.isPlayEnabledGame())) && w.a(Boolean.valueOf(game2.isInstanceInstalled()), Boolean.valueOf(game.isInstanceInstalled())) && w.a(game2.getInstancePackageName(), game.getInstancePackageName()) && w.a(Integer.valueOf(game2.getGameplayAclStatus()), Integer.valueOf(game.getGameplayAclStatus())) && w.a(Integer.valueOf(game2.getAchievementTotalCount()), Integer.valueOf(game.getAchievementTotalCount())) && w.a(Integer.valueOf(game2.getLeaderboardCount()), Integer.valueOf(game.getLeaderboardCount()));
    }

    public static String b(Game game) {
        return w.c(game).a("ApplicationId", game.getApplicationId()).a("DisplayName", game.getDisplayName()).a("PrimaryCategory", game.getPrimaryCategory()).a("SecondaryCategory", game.getSecondaryCategory()).a("Description", game.getDescription()).a("DeveloperName", game.getDeveloperName()).a("IconImageUri", game.getIconImageUri()).a("HiResImageUri", game.getHiResImageUri()).a("FeaturedImageUri", game.getFeaturedImageUri()).a("PlayEnabledGame", Boolean.valueOf(game.isPlayEnabledGame())).a("InstanceInstalled", Boolean.valueOf(game.isInstanceInstalled())).a("InstancePackageName", game.getInstancePackageName()).a("GameplayAclStatus", Integer.valueOf(game.getGameplayAclStatus())).a("AchievementTotalCount", Integer.valueOf(game.getAchievementTotalCount())).a("LeaderboardCount", Integer.valueOf(game.getLeaderboardCount())).toString();
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public boolean equals(Object obj) {
        return a(this, obj);
    }

    @Override
    public Game freeze() {
        return this;
    }

    @Override
    public int getAchievementTotalCount() {
        return this.cq;
    }

    @Override
    public String getApplicationId() {
        return this.ce;
    }

    @Override
    public String getDescription() {
        return this.ch;
    }

    @Override
    public void getDescription(CharArrayBuffer dataOut) {
        ax.b(this.ch, dataOut);
    }

    @Override
    public String getDeveloperName() {
        return this.ci;
    }

    @Override
    public void getDeveloperName(CharArrayBuffer dataOut) {
        ax.b(this.ci, dataOut);
    }

    @Override
    public String getDisplayName() {
        return this.bm;
    }

    @Override
    public void getDisplayName(CharArrayBuffer dataOut) {
        ax.b(this.bm, dataOut);
    }

    @Override
    public Uri getFeaturedImageUri() {
        return this.cl;
    }

    @Override
    public int getGameplayAclStatus() {
        return this.cp;
    }

    @Override
    public Uri getHiResImageUri() {
        return this.ck;
    }

    @Override
    public Uri getIconImageUri() {
        return this.cj;
    }

    @Override
    public String getInstancePackageName() {
        return this.co;
    }

    @Override
    public int getLeaderboardCount() {
        return this.cr;
    }

    @Override
    public String getPrimaryCategory() {
        return this.cf;
    }

    @Override
    public String getSecondaryCategory() {
        return this.cg;
    }

    public int hashCode() {
        return a(this);
    }

    @Override
    public boolean isInstanceInstalled() {
        return this.cn;
    }

    @Override
    public boolean isPlayEnabledGame() {
        return this.cm;
    }

    public String toString() {
        return b(this);
    }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeString(this.ce);
        dest.writeString(this.bm);
        dest.writeString(this.cf);
        dest.writeString(this.cg);
        dest.writeString(this.ch);
        dest.writeString(this.ci);
        dest.writeString(this.cj == null ? null : this.cj.toString());
        dest.writeString(this.ck == null ? null : this.ck.toString());
        dest.writeString(this.cl != null ? this.cl.toString() : null);
        dest.writeInt(this.cm ? 1 : 0);
        dest.writeInt(this.cn ? 1 : 0);
        dest.writeString(this.co);
        dest.writeInt(this.cp);
        dest.writeInt(this.cq);
        dest.writeInt(this.cr);
    }
}
