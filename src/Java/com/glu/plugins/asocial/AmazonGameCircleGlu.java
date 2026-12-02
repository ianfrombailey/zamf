package com.glu.plugins.asocial;

import android.content.Context;
import android.app.AlarmManager;
import android.app.PendingIntent;
import android.content.SharedPreferences;
import com.amazon.ags.api.AGResponseCallback;
import com.amazon.ags.api.AmazonGames;
import com.amazon.ags.api.AmazonGamesCallback;
import com.amazon.ags.api.AmazonGamesClient;
import com.amazon.ags.api.AmazonGamesFeature;
import com.amazon.ags.api.AmazonGamesStatus;
import com.amazon.ags.api.ErrorCode;
import com.amazon.ags.api.RequestResponse;
import com.amazon.ags.api.achievements.AchievementsClient;
import com.amazon.ags.api.achievements.GetAchievementResponse;
import com.amazon.ags.api.achievements.UpdateProgressResponse;
import com.amazon.ags.api.leaderboards.GetPlayerScoreResponse;
import com.amazon.ags.api.leaderboards.LeaderboardsClient;
import com.amazon.ags.api.leaderboards.SubmitScoreResponse;
import com.amazon.ags.api.overlay.PopUpLocation;
import com.amazon.ags.api.profiles.Player;
import com.amazon.ags.api.profiles.RequestPlayerProfileResponse;
import com.amazon.ags.api.whispersync.RevertMultiFileCallback;
import com.amazon.ags.api.whispersync.SynchronizeMultiFileCallback;
import com.amazon.ags.api.whispersync.SynchronizeMultiFileProgressRequest;
import com.amazon.ags.api.whispersync.SynchronizeMultiFileRequest;
import com.amazon.ags.api.whispersync.WhisperSyncClient;
import com.amazon.ags.constants.LeaderboardFilter;
import com.amazon.ags.constants.whispersync.ConflictStrategy;
import com.glu.blammo.Blammo;
import java.io.IOException;
import java.util.EnumSet;

public class AmazonGameCircleGlu {
    public static final int AMAZON_ACHIEVEMENTS = 2;
    public static final int AMAZON_LEADERBOARDS = 4;
    public static final int AMAZON_WHISPERSYNC = 1;
    public static final String CONFLICT_STRATEGY_AUTO_TO_CLOUD = "AUTO_RESOLVE_TO_CLOUD";
    public static final String CONFLICT_STRATEGY_AUTO_TO_IGNORE = "AUTO_RESOLVE_TO_IGNORE";
    public static final String CONFLICT_STRATEGY_PLAYER_SELECT = "PLAYER_SELECT";
    private static final String SHAREDPREF_KEY_HAS_DATA = "HAS_DATA";
    private static final String SHAREDPREF_KEY_PREVIOUS_SYNC_DESC = "PREVIOUS_SYNC_DESC";
    public static final String SHAREDPREF_KEY_PREVIOUS_SYNC_LEVEL = "PREVIOUS_SYNC_LEVEL";
    public static final String SHAREDPREF_KEY_PREVIOUS_SYNC_TIME = "PREVIOUS_SYNC_TIME";
    public static final long SYNC_INTERVAL = 60000;
    private static AchievementsClient acClient;
    private static AmazonGames agsClient;
    private static boolean connected;
    private static LeaderboardsClient lbClient;
    private static WhisperSyncClient whisperSync;
    private static SynchronizeMultiFileCallback whisperSyncCallback;

    public static void Init(String gameObjectName, final int supportedGCFeatures) {
        ASocial.Log("AmazonGameCircle.Init(" + gameObjectName + "," + supportedGCFeatures + ")");
        SharedPreferences sprefs = Blammo.instance.getSharedPreferences(ASocial.SHAREDPREF_NAME, 0);
        final boolean hasData = sprefs.getBoolean(SHAREDPREF_KEY_HAS_DATA, false);
        if (!hasData) {
            SharedPreferences.Editor editor = sprefs.edit();
            editor.putBoolean(SHAREDPREF_KEY_HAS_DATA, true);
            editor.commit();
        }
        connected = false;
        whisperSyncCallback = new SynchronizeMultiFileCallback() {
            @Override
            public void onAlreadySynchronized() {
                ASocial.Log("onAlreadySynchronized()");
            }

            @Override
            public void onConflictDeferral() {
                ASocial.Log("onConflictDeferral()");
            }

            @Override
            public void onGameUploadSuccess() {
                ASocial.Log("onGameUploadSuccess()");
            }

            @Override
            public void onSynchronizeFailure(ErrorCode errorCode) {
                ASocial.Log("onSynchronizeFailure(" + errorCode + ")");
            }

            @Override
            public void onNewGameData() {
                ASocial.Log("onNewGameData()");
                try {
                    if (AmazonGameCircleGlu.whisperSync != null) {
                        AmazonGameCircleGlu.whisperSync.unpackNewMultiFileGameData();
                        AmazonGameCircleGlu.RelaunchGame();
                    } else {
                        ASocial.Log("ERROR: WhisperSyncClient not initialized.");
                    }
                } catch (IOException e) {
                    if (ASocial.DEBUG) {
                        e.printStackTrace();
                    }
                }
            }
        };
        Blammo.instance.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                EnumSet<AmazonGamesFeature> myGameFeatures = EnumSet.of(AmazonGamesFeature.Whispersync);
                if ((supportedGCFeatures & 2) == 2 && (supportedGCFeatures & 4) == 4) {
                    myGameFeatures = EnumSet.of(AmazonGamesFeature.Whispersync, AmazonGamesFeature.Achievements, AmazonGamesFeature.Leaderboards);
                } else if ((supportedGCFeatures & 2) != 2 && (supportedGCFeatures & 4) == 4) {
                    myGameFeatures = EnumSet.of(AmazonGamesFeature.Whispersync, AmazonGamesFeature.Leaderboards);
                } else if ((supportedGCFeatures & 2) == 2 && (supportedGCFeatures & 4) != 4) {
                    myGameFeatures = EnumSet.of(AmazonGamesFeature.Whispersync, AmazonGamesFeature.Achievements);
                }
                AmazonGameCircleGlu.agsClient = AmazonGamesClient.initialize(Blammo.instance.getApplication(), new AmazonGamesCallback() {
                    @Override
                    public void onServiceReady() {
                        ASocial.Log("onServiceReady()");
                        AmazonGameCircleGlu.connected = true;
                        AmazonGameCircleGlu.whisperSync = AmazonGamesClient.getInstance().getWhisperSyncClient();
                        SynchronizeMultiFileRequest syncRequest = new SynchronizeMultiFileRequest(AmazonGameCircleGlu.whisperSyncCallback);
                        if (!hasData) {
                            syncRequest.setConflictStrategy(ConflictStrategy.AUTO_RESOLVE_TO_CLOUD);
                        }
                        if (AmazonGameCircleGlu.whisperSync != null) {
                            AmazonGameCircleGlu.whisperSync.synchronize(syncRequest);
                        } else {
                            ASocial.Log("ERROR: WhisperSyncClient not initialized.");
                        }
                    }

                    @Override
                    public void onServiceNotReady(AmazonGamesStatus reason) {
                        AmazonGameCircleGlu.connected = false;
                        switch (reason) {
                            case CANNOT_BIND:
                                ASocial.Log("CANNOT_BIND");
                                break;
                            case CANNOT_AUTHORIZE:
                                ASocial.Log("CANNOT_AUTHORIZE");
                                break;
                            case NOT_AUTHORIZED:
                                ASocial.Log("NOT_AUTHORIZED");
                                break;
                            case NOT_AUTHENTICATED:
                                ASocial.Log("NOT_AUTHENTICATED");
                                break;
                        }
                    }
                }, myGameFeatures);
                AmazonGameCircleGlu.acClient = AmazonGameCircleGlu.agsClient.getAchievementsClient();
                AmazonGameCircleGlu.lbClient = AmazonGameCircleGlu.agsClient.getLeaderboardsClient();
                AmazonGameCircleGlu.agsClient.setPopUpLocation(PopUpLocation.BOTTOM_LEFT);
            }
        });
    }

    public static boolean IsConnected() {
        return connected;
    }

    public static void Sync(String description, String conflictStrategy) {
        ASocial.Log("AmazonGameCircle.Sync( " + description + ", " + conflictStrategy + " )");
        SharedPreferences sprefs = Blammo.instance.getSharedPreferences(ASocial.SHAREDPREF_NAME, 0);
        if (description != null && !description.equals("")) {
            SharedPreferences.Editor editor = sprefs.edit();
            editor.putString(SHAREDPREF_KEY_PREVIOUS_SYNC_DESC, description);
            editor.commit();
        } else {
            description = sprefs.getString(SHAREDPREF_KEY_PREVIOUS_SYNC_DESC, null);
        }
        if (whisperSync != null && whisperSyncCallback != null) {
            SynchronizeMultiFileProgressRequest syncRequest = new SynchronizeMultiFileProgressRequest(whisperSyncCallback);
            if (description != null) {
                syncRequest.setDescription(description);
            }
            if (conflictStrategy != null && !conflictStrategy.equals("")) {
                syncRequest.setConflictStrategy(ConflictStrategy.valueOf(conflictStrategy));
            }
            whisperSync.synchronizeProgress(syncRequest);
        }
    }

    public static void RequestRevert() {
        ASocial.Log("AmazonGameCircle.RequestRevert()");
        if (whisperSync != null) {
            whisperSync.requestRevert(new RevertMultiFileCallback() {
                @Override
                public void onPlayerCancelled() {
                    ASocial.Log("onPlayerCancelled()");
                }

                @Override
                public void onRevertFailure(ErrorCode error) {
                    ASocial.Log("onRevertFailure()");
                }

                @Override
                public void onRevertedGameData() {
                    ASocial.Log("onRevertedGameData()");
                    try {
                        if (AmazonGameCircleGlu.whisperSync != null) {
                            AmazonGameCircleGlu.whisperSync.unpackNewMultiFileGameData();
                            AmazonGameCircleGlu.RelaunchGame();
                        } else {
                            ASocial.Log("ERROR: WhisperSyncClient not initialized.");
                        }
                    } catch (IOException e) {
                        if (ASocial.DEBUG) {
                            e.printStackTrace();
                        }
                    }
                }
            });
        }
    }

    public static void GetPlayerName() {
        ASocial.Log("AmazonGameCircle.GetPlayerName()");
        agsClient.getProfilesClient().getLocalPlayerProfile(new Object[0]).setCallback(new AGResponseCallback<RequestPlayerProfileResponse>() {
            @Override
            public void onComplete(RequestPlayerProfileResponse result) {
                if (result.isError()) {
                    ASocial.Log("AmazonGameCircle.GetPlayerName Failed!!!");
                } else {
                    Player p = result.getPlayer();
                    ASocial.Log("AmazonGameCircle.GetPlayerName Success! Player Alias = " + p.getAlias());
                }
            }
        });
    }

    private static PopUpLocation getPopUpLocation(int location) {
        switch (location) {
            case 1:
                return PopUpLocation.BOTTOM_CENTER;
            case 2:
                return PopUpLocation.BOTTOM_LEFT;
            case 3:
                return PopUpLocation.BOTTOM_RIGHT;
            case 4:
                return PopUpLocation.TOP_CENTER;
            case 5:
                return PopUpLocation.TOP_LEFT;
            case 6:
                return PopUpLocation.TOP_RIGHT;
            default:
                return PopUpLocation.BOTTOM_LEFT;
        }
    }

    public static void SetPopUpLocation(int location) {
        ASocial.Log("AmazonGameCircle.SetPopUpLocation(" + location + ")");
        agsClient.setPopUpLocation(getPopUpLocation(location));
    }

    public static void UpdateProgress(String achievementID, float percentComplete) {
        ASocial.Log("AmazonGameCircle.UpdateProgress(" + achievementID + "," + percentComplete + ")");
        acClient.updateProgress(achievementID, percentComplete, Blammo.instance).setCallback(new AGResponseCallback<UpdateProgressResponse>() {
            @Override
            public void onComplete(UpdateProgressResponse result) {
                if (result.isError()) {
                    ASocial.Log("AmazonGameCircle.UpdateProgress Failed!!!");
                } else {
                    ASocial.Log("AmazonGameCircle.UpdateProgress Success!!!");
                }
            }
        });
    }

    public static void ShowAchievementsOverlay() {
        ASocial.Log("AmazonGameCircle.ShowAchievementsOverlay()");
        acClient.showAchievementsOverlay(new Object[0]);
    }

    public static void ResetAchievement(final String achievementID) {
        ASocial.Log("AmazonGameCircle.ResetAchievement(" + achievementID + ")");
        acClient.resetAchievement(achievementID, Blammo.instance).setCallback(new AGResponseCallback<RequestResponse>() {
            @Override
            public void onComplete(RequestResponse result) {
                if (result.isError()) {
                    ASocial.Log("AmazonGameCircle.ResetAchievement()- onComplete() - Achievement=" + achievementID + " reset Failed!!!");
                } else {
                    ASocial.Log("AmazonGameCircle.ResetAchievement() - onComplete() - Achievement=" + achievementID + " reset successfully!!!");
                }
            }
        });
    }

    public static void ResetAchievements() {
        ASocial.Log("AmazonGameCircle.ResetAchievements()");
        acClient.resetAchievements(Blammo.instance).setCallback(new AGResponseCallback<RequestResponse>() {
            @Override
            public void onComplete(RequestResponse result) {
                if (result.isError()) {
                    ASocial.Log("AmazonGameCircle.ResetAchievements() - onComplete() Failed!!!");
                } else {
                    ASocial.Log("AmazonGameCircle.ResetAchievements() - onComplete() Success!!!");
                }
            }
        });
    }

    public static void GetAchivementPercentileComplete(final String achievementID) {
        ASocial.Log("AmazonGameCircle.GetAchivementPercentileComplete(" + achievementID + ")");
        acClient.getAchievement(achievementID, new Object[0]).setCallback(new AGResponseCallback<GetAchievementResponse>() {
            @Override
            public void onComplete(GetAchievementResponse result) {
                if (result.isError()) {
                    ASocial.LogError("AmazonGameCircle.GetAchivementPercentileComplete Error tyring to getAchievement " + achievementID);
                    return;
                }
                ASocial.Log("AmazonGameCircle.GetAchivementPercentileComplete found achievement " + result.getAchievement().getTitle());
                if (Blammo.instance != null) {
                    String str = "" + result.getAchievement().getProgress();
                }
            }
        });
    }

    public static void IsAchievementHidden(final String achievementID) {
        ASocial.Log("AmazonGameCircle.IsAchievementHidden(" + achievementID + ")");
        acClient.getAchievement(achievementID, new Object[0]).setCallback(new AGResponseCallback<GetAchievementResponse>() {
            @Override
            public void onComplete(GetAchievementResponse result) {
                if (result.isError()) {
                    ASocial.LogError("AmazonGameCircle.IsAchievementHidden Error tyring to getAchievement " + achievementID);
                    return;
                }
                ASocial.Log("AmazonGameCircle.IsAchievementHidden found achievement " + result.getAchievement().getTitle());
                if (Blammo.instance != null) {
                    String str = "" + result.getAchievement().isHidden();
                }
            }
        });
    }

    public static void IsAchievementUnlocked(final String achievementID) {
        ASocial.Log("AmazonGameCircle.IsAchievementUnlocked(" + achievementID + ")");
        acClient.getAchievement(achievementID, new Object[0]).setCallback(new AGResponseCallback<GetAchievementResponse>() {
            @Override
            public void onComplete(GetAchievementResponse result) {
                if (result.isError()) {
                    ASocial.LogError("AmazonGameCircle.IsAchievementUnlocked Error tyring to getAchievement " + achievementID);
                    return;
                }
                ASocial.Log("AmazonGameCircle.IsAchievementUnlocked found achievement " + result.getAchievement().getTitle());
                if (Blammo.instance != null) {
                    String str = "" + result.getAchievement().isUnlocked();
                }
            }
        });
    }

    public static void SubmitScore(String leaderboardID, long score) {
        ASocial.Log("AmazonGameCircle.SubmitScore(" + leaderboardID + "," + score + ")");
        lbClient.submitScore(leaderboardID, score, new Object[0]).setCallback(new AGResponseCallback<SubmitScoreResponse>() {
            @Override
            public void onComplete(SubmitScoreResponse result) {
                if (result.isError()) {
                    ASocial.Log("AmazonGameCircle.SubmitScore Failed!!!");
                } else {
                    ASocial.Log("AmazonGameCircle.SubmitScore Success!!!");
                }
            }
        });
    }

    public static void ShowLeaderboardsOverlay() {
        ASocial.Log("AmazonGameCircle.ShowLeaderboardsOverlay()");
        lbClient.showLeaderboardsOverlay(new Object[0]);
    }

    private static LeaderboardFilter getFilter(String lbFilter) {
        ASocial.Log("AmazonGameCircle.getFilter(" + lbFilter + ")");
        if (lbFilter.equals("FRIENDS_ALL_TIME")) {
            return LeaderboardFilter.FRIENDS_ALL_TIME;
        }
        if (lbFilter.equals("GLOBAL_ALL_TIME")) {
            return LeaderboardFilter.GLOBAL_ALL_TIME;
        }
        if (lbFilter.equals("GLOBAL_DAY")) {
            return LeaderboardFilter.GLOBAL_DAY;
        }
        if (lbFilter.equals("GLOBAL_WEEK")) {
            return LeaderboardFilter.GLOBAL_WEEK;
        }
        return null;
    }

    public static void GetLBScore(final String leaderboardID, String lbFilter) {
        ASocial.Log("AmazonGameCircle.GetLBScore(" + leaderboardID + "," + lbFilter + ")");
        lbClient.getLocalPlayerScore(leaderboardID, getFilter(lbFilter), new Object[0]).setCallback(new AGResponseCallback<GetPlayerScoreResponse>() {
            @Override
            public void onComplete(GetPlayerScoreResponse result) {
                if (result.isError()) {
                    ASocial.LogError("AmazonGameCircle.GetLBScore Error tyring to get Leaderboard " + leaderboardID);
                } else if (Blammo.instance != null) {
                    String str = "" + result.getScoreValue();
                }
            }
        });
    }

    public static void GetLBRank(final String leaderboardID, String lbFilter) {
        ASocial.Log("AmazonGameCircle.GetLBRank(" + leaderboardID + "," + lbFilter + ")");
        lbClient.getLocalPlayerScore(leaderboardID, getFilter(lbFilter), new Object[0]).setCallback(new AGResponseCallback<GetPlayerScoreResponse>() {
            @Override
            public void onComplete(GetPlayerScoreResponse result) {
                if (result.isError()) {
                    ASocial.LogError("AmazonGameCircle.GetLBScore Error tyring to get Leaderboard " + leaderboardID);
                } else if (Blammo.instance != null) {
                    String str = "" + result.getRank();
                }
            }
        });
    }

    private static void RelaunchGame() {
        Blammo.instance.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                PendingIntent pi = PendingIntent.getActivity(Blammo.instance, 0, Blammo.instance.getPackageManager().getLaunchIntentForPackage(Blammo.instance.getPackageName()), 0);
                AlarmManager am = (AlarmManager) Blammo.instance.getSystemService(Context.ALARM_SERVICE);
                am.set(0, System.currentTimeMillis() + 2000, pi);
                Blammo.instance.finish();
            }
        });
    }
}
