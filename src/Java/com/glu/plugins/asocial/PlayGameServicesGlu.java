package com.glu.plugins.asocial;

import android.app.AlertDialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.SharedPreferences;
import android.util.Log;
import com.glu.plugins.ajavatools.AJTUtil;
import com.google.android.gms.common.GooglePlayServicesUtil;
import com.google.android.gms.games.multiplayer.realtime.RoomConfig;
import com.google.android.gms.plus.GooglePlusUtil;

public class PlayGameServicesGlu {
    public static final int DATA_STATE_KEY = 0;
    public static final int IDENTIFIER_STATE_KEY = 3;
    private static final String SHAREDPREF_KEY_PGS_LOGIN = "GGS_AutoLogin";
    private static ASocialCallbacks callbacks;
    private static byte[] currentData;
    private static ASocialPlatformEnvironment platformEnvironment;
    private static PlayGameServicesImpl pgsHandle = null;
    private static boolean isSavingToCloud = false;
    private static boolean isLoadingFromCloud = false;

    public static void Init(ASocialCallbacks cb, ASocialPlatformEnvironment pe, int clientsToUse, boolean isDebug) {
        Log.d("ASocial", "GoogleGameServicesGlu.Init()");
        callbacks = cb;
        platformEnvironment = pe;
        isSavingToCloud = false;
        isLoadingFromCloud = false;
        currentData = null;
        pgsHandle = new PlayGameServicesImpl();
        pgsHandle.Init(callbacks, platformEnvironment, clientsToUse);
        platformEnvironment.getCurrentActivity().getSharedPreferences(ASocial.SHAREDPREF_NAME, 0);
        ASocial.Log("mAutoSignIn retreived = " + BaseGameImpl.mAutoSignIn);
    }

    public static void SetMPMessageDataPath(String path) {
        ASocial.Log("PlayGameServicesGlu.SetMPMessageDataPath(" + path + ")");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.SetMPMessageDataPath(path);
        }
    }

    public static void onStop() {
        ASocial.Log("PlayGameServicesGlu.onStop()");
        if (pgsHandle != null) {
            pgsHandle.onStop();
        }
    }

    public static void onResume() {
        ASocial.Log("PlayGameServicesGlu.onResume()");
        if (pgsHandle != null) {
            pgsHandle.onResume();
        }
    }

    public static void onActivityResult(int requestCode, int responseCode, Intent intent) {
        ASocial.Log("PlayGameServicesGlu.onActivityResult(" + requestCode + ", " + responseCode + "," + intent + ")");
        if (pgsHandle != null) {
            pgsHandle.onActivityResult(requestCode, responseCode, intent);
        }
    }

    public static void SetWaitDialogDisplay(boolean showDialog) {
        ASocial.Log("PlayGameServicesGlu.SetWaitDialogDisplay(" + showDialog + ")");
        if (pgsHandle != null) {
            pgsHandle.SetWaitDialogDisplay(showDialog);
        }
    }

    public static int IsPlayGameServicesAvailable() {
        ASocial.Log("PlayGameServicesGlu.IsPlayGameServicesAvailable()");
        return GooglePlayServicesUtil.isGooglePlayServicesAvailable(platformEnvironment.getCurrentActivity());
    }

    public static void SignIn(boolean signInPrompt) {
        ASocial.Log("GoogleGameServicesGlu.SignIn(" + signInPrompt + ")");
        if (AJTUtil.GetRunCount() <= 1) {
            DisplayStartupSignInMessage();
        }
    }

    public static void SignIn() {
        ASocial.Log("GoogleGameServicesGlu.SignIn()");
        if (pgsHandle != null) {
            platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    PlayGameServicesGlu.pgsHandle.SignIn();
                    SharedPreferences sprefs = PlayGameServicesGlu.platformEnvironment.getCurrentActivity().getSharedPreferences(ASocial.SHAREDPREF_NAME, 0);
                    SharedPreferences.Editor editor = sprefs.edit();
                    editor.putBoolean(PlayGameServicesGlu.SHAREDPREF_KEY_PGS_LOGIN, true);
                    editor.commit();
                }
            });
        }
    }

    public static void SignOut() {
        ASocial.Log("GoogleGameServicesGlu.SignOut()");
        if (pgsHandle != null) {
            platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    SharedPreferences sprefs = PlayGameServicesGlu.platformEnvironment.getCurrentActivity().getSharedPreferences(ASocial.SHAREDPREF_NAME, 0);
                    SharedPreferences.Editor editor = sprefs.edit();
                    editor.putBoolean(PlayGameServicesGlu.SHAREDPREF_KEY_PGS_LOGIN, false);
                    editor.commit();
                    PlayGameServicesGlu.pgsHandle.signOut();
                }
            });
        }
    }

    public static void SetRoomVariant(int roomVariant) {
        ASocial.Log("GoogleGameServicesGlu.SetRoomVariant(" + roomVariant + ")");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.SetRoomVariant(roomVariant);
        }
    }

    public static String GetCurrentPlayerID() {
        ASocial.Log("GoogleGameServicesGlu.GetCurrentPlayerID()");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetCurrentPlayerID();
    }

    public static void LoadTopScores(String leaderboardid, int span, int leaderboardCollection, int maxResults) {
        ASocial.Log("PlayGameServicesGlu.LoadTopScores(" + leaderboardid + ", " + span + ", " + leaderboardCollection + ", " + maxResults + ")");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.LoadTopScores(leaderboardid, span, leaderboardCollection, maxResults);
        }
    }

    public static int GetCountForRetrievedLeaderboards(String leaderboardID) {
        ASocial.Log("PlayGameServicesGlu.GetCountForRetrievedLeaderboards(" + leaderboardID + ")");
        if (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) {
            return 0;
        }
        return pgsHandle.GetCountForRetrievedLeaderboards(leaderboardID);
    }

    public static String GetLeaderboardInfoForIndex(String leaderboardID, int index) {
        ASocial.Log("PlayGameServicesGlu.GetLeaderboardInfoForIndex(" + leaderboardID + ", " + index + ")");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetLeaderboardInfoForIndex(leaderboardID, index);
    }

    public static int GetFriendsCount() {
        ASocial.Log("GoogleGameServicesGlu.GetFriendsCount");
        if (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) {
            return 0;
        }
        return pgsHandle.GetFriendsCount();
    }

    public static String GetFriendsIDAtIndex(int index) {
        ASocial.Log("GoogleGameServicesGlu.GetFriendsIDAtIndex");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetFriendsIDAtIndex(index);
    }

    public static String GetFriendsDisplayNameAtIndex(int index) {
        ASocial.Log("GoogleGameServicesGlu.GetFriendsDisplayNameAtIndex");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetFriendsDisplayNameAtIndex(index);
    }

    public static String GetFriendsNameAtIndex(int index) {
        ASocial.Log("GoogleGameServicesGlu.GetFriendsNameAtIndex");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetFriendsNameAtIndex(index);
    }

    public static boolean GetFriendsisHasAppAtIndex(int index) {
        ASocial.Log("GoogleGameServicesGlu.GetFriendsisHasAppAtIndex");
        if (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) {
            return false;
        }
        return pgsHandle.GetFriendsisHasAppAtIndex(index);
    }

    public static void GetPeoplePlayingApp() {
        ASocial.Log("GoogleGameServicesGlu.GetPeoplePlayingApp");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.GetPeoplePlayingApp();
        }
    }

    public static void ClosePersonBuffer() {
        ASocial.Log("GoogleGameServicesGlu.ClosePersonBuffer()");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.ClosePersonBuffer();
        }
    }

    public static void AutoMatch(int minAutoMatchPlayers, int maxAutoMatchPlayers) {
        ASocial.Log("GoogleGameServicesGlu.AutoMatch()");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.CreateMatch(RoomConfig.createAutoMatchCriteria(minAutoMatchPlayers, maxAutoMatchPlayers, 0L), null);
        }
    }

    public static void SendMessage(byte[] msg, String participantID, boolean reliable) {
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.SendMessage(msg, participantID, reliable);
        }
    }

    public static void SendMessage(byte[] msg, boolean reliable) {
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.SendMessage(msg, reliable);
        }
    }

    public static byte[] GetReceivedMessage() {
        if (pgsHandle != null) {
            return pgsHandle.GetReceivedMessage();
        }
        return null;
    }

    public static void LeaveMatch() {
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.LeaveMatch();
        }
    }

    public static void resolveConflict(boolean serverResolve, int stateKey, String ver, byte[] data) {
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.resolveConflict(serverResolve, stateKey, ver, data);
        }
    }

    public static boolean SignedIn() {
        if (pgsHandle != null) {
            return pgsHandle.mSignedIn;
        }
        ASocial.LogError("GoogleGameServicesGlu.SignedIn(), called before Init()");
        return false;
    }

    public static String GetDisplayName() {
        ASocial.Log("PlayGameServicesGlu.GetDisplayName()");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetDisplayName();
    }

    public static String GetParticipantID() {
        ASocial.Log("GoogleGameServicesGlu.GetParticipantID()");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetParticipantID();
    }

    public static String GetParticipantsIdFromPlayerId(String playerID) {
        ASocial.Log("GoogleGameServicesGlu.GetParticipantsIdFromPlayerId()");
        return (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) ? "" : pgsHandle.GetParticipantsIdFromPlayerId(playerID);
    }

    public static int GetParticipantsCount() {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsCount()");
        if (pgsHandle == null || pgsHandle.IsAnyClientDisconnected()) {
            return 0;
        }
        return pgsHandle.GetParticipantsCount();
    }

    public static String GetParticipantsIdAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsIdAtIndex()");
        return pgsHandle != null ? pgsHandle.GetParticipantsIdAtIndex(idx) : "";
    }

    public static String GetParticipantsDisplayNameAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsDisplayNameAtIndex()");
        return pgsHandle != null ? pgsHandle.GetParticipantsDisplayNameAtIndex(idx) : "";
    }

    public static String GetParticipantsHiResUriAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsHiResUriAtIndex()");
        return pgsHandle != null ? pgsHandle.GetParticipantsHiResUriAtIndex(idx) : "";
    }

    public static String GetParticipantsIconImageUriAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsIconImageUriAtIndex()");
        return pgsHandle != null ? pgsHandle.GetParticipantsIconImageUriAtIndex(idx) : "";
    }

    public static int GetParticipantsStatusAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsStatusAtIndex()");
        if (pgsHandle != null) {
            return pgsHandle.GetParticipantsStatusAtIndex(idx);
        }
        return 0;
    }

    public static int GetParticipantsPlacingAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsPlacingAtIndex()");
        if (pgsHandle != null) {
            return pgsHandle.GetParticipantsPlacingAtIndex(idx);
        }
        return 0;
    }

    public static boolean GetParticipantsHasPlacingAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsHasPlacingAtIndex()");
        if (pgsHandle != null) {
            return pgsHandle.GetParticipantsHasPlacingAtIndex(idx);
        }
        return false;
    }

    public static int GetParticipantsResultTypeAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsResultTypeAtIndex()");
        if (pgsHandle != null) {
            return pgsHandle.GetParticipantsResultTypeAtIndex(idx);
        }
        return 0;
    }

    public static boolean GetParticipantsHasResultAtIndex(int idx) {
        ASocial.Log("PlayGameServicesGlu.GetParticipantsHasResultAtIndex()");
        if (pgsHandle != null) {
            return pgsHandle.GetParticipantsHasResultAtIndex(idx);
        }
        return false;
    }

    public static boolean IsParticipantAtIndexConnectedToRoom(int idx) {
        ASocial.Log("PlayGameServicesGlu.IsParticipantAtIndexConnectedToRoom()");
        if (pgsHandle != null) {
            return pgsHandle.IsParticipantAtIndexConnectedToRoom(idx);
        }
        return false;
    }

    public static boolean IsParticipantAtIndexTheRoomCreator(int idx) {
        ASocial.Log("PlayGameServicesGlu.IsParticipantAtIndexTheRoomCreator()");
        if (pgsHandle != null) {
            return pgsHandle.IsParticipantAtIndexTheRoomCreator(idx);
        }
        return false;
    }

    public static String GetRoomCreatorID() {
        ASocial.Log("PlayGameServicesGlu.GetRoomCreatorID()");
        return pgsHandle != null ? pgsHandle.GetRoomCreatorID() : "";
    }

    public static void MPInviteStart(int minOpponents, int maxOpponents) {
        ASocial.Log("PlayGameServicesGlu.MPInviteStart(" + minOpponents + ", " + maxOpponents + ")");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.MPInvite(minOpponents, maxOpponents);
        }
    }

    public static void ViewMPInvites() {
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.OpenMPInvitesOverlay();
        }
    }

    public static void OnDestroy() {
        if (pgsHandle != null) {
            pgsHandle.onDestroy();
        }
    }

    public static void UpdateAchievement(String achievementID, float progress, boolean dontShowSignInPrompt) {
        ASocial.Log("GoogleGameServicesGlu.UpdateAchievement(" + achievementID + "," + progress + ")");
        if (pgsHandle == null) {
            ASocial.LogError("GoogleGameServicesGlu.UpdateAchievement(), called before Init()");
            return;
        }
        if (pgsHandle.mSignedIn) {
            int rID = platformEnvironment.getCurrentActivity().getResources().getIdentifier(achievementID, "string", platformEnvironment.getCurrentActivity().getPackageName());
            if (rID == 0) {
                ASocial.LogError("Unable to find resourceID for achievementID = " + achievementID + " Will not be updating this achievement at this point.");
                return;
            }
            ASocial.Log("Found ResourceID:" + rID);
            String str = platformEnvironment.getCurrentActivity().getApplicationContext().getString(rID);
            ASocial.Log("ResourceIDStr:" + str);
            pgsHandle.LoadAchievementsAndIncrementAchievement(str, progress);
            return;
        }
        if (!pgsHandle.hasDisplayedWarning && !dontShowSignInPrompt) {
            pgsHandle.hasDisplayedWarning = true;
            DisplaySignInMessage(GetStringUsingResourceName("achievements_not_available_title"), GetStringUsingResourceName("achievements_not_available_message"));
        }
    }

    public static void UnlockAchievement(String achievementID, boolean dontShowSignInPrompt) {
        if (pgsHandle == null) {
            ASocial.LogError("GoogleGameServicesGlu.UnlockAchievement(), called before Init()");
            return;
        }
        if (pgsHandle.mSignedIn) {
            ASocial.Log("GoogleGameServicesGlu.UnlockAchievement(" + achievementID + ")");
            int rID = platformEnvironment.getCurrentActivity().getResources().getIdentifier(achievementID, "string", platformEnvironment.getCurrentActivity().getPackageName());
            if (rID == 0) {
                ASocial.LogError("Unable to find resourceID for achievementID = " + achievementID + " Will not be updating this achievement at this point.");
                return;
            }
            ASocial.Log("Found ResourceID:" + rID);
            String str = platformEnvironment.getCurrentActivity().getApplicationContext().getString(rID);
            ASocial.Log("ResourceIDStr:" + str);
            pgsHandle.mGamesClient.unlockAchievement(str);
            return;
        }
        if (!pgsHandle.hasDisplayedWarning && !dontShowSignInPrompt) {
            pgsHandle.hasDisplayedWarning = true;
            DisplaySignInMessage(GetStringUsingResourceName("achievements_not_available_title"), GetStringUsingResourceName("achievements_not_available_message"));
        }
    }

    public static void SubmitScore(String leaderboardID, int score, boolean dontShowSignInPrompt) {
        if (pgsHandle == null) {
            ASocial.LogError("GoogleGameServicesGlu.SubmitScore(), called before Init()");
            return;
        }
        if (pgsHandle.mSignedIn) {
            ASocial.Log("GoogleGameServicesGlu.SubmitScore(" + leaderboardID + "," + score + ")");
            int rID = platformEnvironment.getCurrentActivity().getResources().getIdentifier(leaderboardID, "string", platformEnvironment.getCurrentActivity().getPackageName());
            if (rID == 0) {
                ASocial.LogError("Unable to find resourceID for leaderboardID = " + leaderboardID + " Will not be updating this leaderboard at this point.");
                return;
            }
            ASocial.Log("Found ResourceID:" + rID);
            String str = platformEnvironment.getCurrentActivity().getApplicationContext().getString(rID);
            ASocial.Log("ResourceIDStr:" + str);
            pgsHandle.mGamesClient.submitScore(str, score);
            return;
        }
        if (!pgsHandle.hasDisplayedWarning && !dontShowSignInPrompt) {
            pgsHandle.hasDisplayedWarning = true;
            DisplaySignInMessage(GetStringUsingResourceName("leaderboards_not_available_title"), GetStringUsingResourceName("leaderboards_not_available_message"));
        }
    }

    public static void ShareAPost(String message, String webUrl) {
        ASocial.Log("PlayGameServicesGlu.ShareAPost(" + message + ", " + webUrl + ")");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.ShareAPost(message, webUrl);
        }
    }

    public static void InviteToInstallApp(String message, String marketUrl, String webUrl) {
        ASocial.Log("PlayGameServicesGlu.InviteToInstallApp(" + message + ", " + marketUrl + ", " + webUrl + ")");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.InviteToInstallApp(message, marketUrl, webUrl);
        }
    }

    public static boolean IsGooglePlusAppInstalled() {
        ASocial.Log("PlayGameServicesGlu.IsGooglePlusAppInstalled()");
        return GooglePlusUtil.checkGooglePlusApp(platformEnvironment.getCurrentActivity()) == 0;
    }

    public static void onShowAchievementsRequested() {
        ASocial.Log("GoogleGameServicesGlu.onShowAchievementsRequested()");
        if (pgsHandle.mSignedIn) {
            pgsHandle.onShowAchievementsRequested();
        } else {
            DisplaySignInMessage(GetStringUsingResourceName("achievements_not_available_title"), GetStringUsingResourceName("achievements_not_available_message"));
        }
    }

    public static void onShowLeaderboardsRequested() {
        ASocial.Log("GoogleGameServicesGlu.onShowLeaderboardsRequested()");
        if (pgsHandle.mSignedIn) {
            pgsHandle.onShowLeaderboardsRequested();
        } else {
            DisplaySignInMessage(GetStringUsingResourceName("leaderboards_not_available_title"), GetStringUsingResourceName("leaderboards_not_available_message"));
        }
    }

    public static void DisplayStartupSignInMessage() {
        DisplaySignInMessage(GetStringUsingResourceName("gPlus_title"), GetStringUsingResourceName("leaderboards_and_achievements_signIn_message"));
    }

    public static void DisplaySignInMessage() {
        ASocial.Log("GoogleGameServicesGlu.DisplaySignInMessage()");
        DisplaySignInMessage(GetStringUsingResourceName("gPlus_signedIn_title"), GetStringUsingResourceName("gPlus_signedIn_message"));
    }

    public static void DisplaySignInMessage(final String title, final String message) {
        ASocial.Log("GoogleGameServicesGlu.DisplaySignInMessage(" + title + ", " + message + ")");
        platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                AlertDialog.Builder myAlertDialog = new AlertDialog.Builder(PlayGameServicesGlu.platformEnvironment.getCurrentActivity());
                myAlertDialog.setTitle(title);
                myAlertDialog.setMessage(message);
                myAlertDialog.setPositiveButton(PlayGameServicesGlu.GetStringUsingResourceName("sign_in"), new DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(DialogInterface arg0, int arg1) {
                        PlayGameServicesGlu.SignIn();
                    }
                });
                myAlertDialog.setNegativeButton(PlayGameServicesGlu.GetStringUsingResourceName("notification_prompt_button_no"), new DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(DialogInterface arg0, int arg1) {
                    }
                });
                myAlertDialog.show();
            }
        });
    }

    public static boolean IsGamesClientConnected() {
        if (pgsHandle != null) {
            return pgsHandle.IsGamesClientConnected();
        }
        return false;
    }

    public static boolean IsAppStateClientConnected() {
        if (pgsHandle != null) {
            return pgsHandle.IsAppStateClientConnected();
        }
        return false;
    }

    public static boolean IsGooglePlusClientConnected() {
        if (pgsHandle != null) {
            return pgsHandle.IsGooglePlusClientConnected();
        }
        return false;
    }

    public static void loadFromCloud() {
        ASocial.Log("GoogleGameServicesGlu.loadFromCloud()");
        if (pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            pgsHandle.loadFromCloud();
        }
    }

    public static void saveToCloud(String identifier, byte[] data) {
        ASocial.Log("GoogleGameServicesGlu.saveToCloud()");
        if (!isSavingToCloud && pgsHandle != null && !pgsHandle.IsAnyClientDisconnected()) {
            isSavingToCloud = true;
            currentData = data;
            pgsHandle.saveToCloud(identifier);
        }
    }

    public static void onSaveIdentifierSuccess() {
        pgsHandle.saveToCloud(currentData);
    }

    public static boolean isSavingToCloud() {
        return isSavingToCloud;
    }

    public static void setIsSavingToCloud(boolean value) {
        isLoadingFromCloud = value;
    }

    public static boolean isLoadingFromCloud() {
        return isLoadingFromCloud;
    }

    public static byte[] getDataToPushToCloud() {
        return currentData;
    }

    public static void resetDataToPushToCloud() {
        currentData = null;
    }

    public static void setIsLoadingFromCloud(boolean value) {
        isLoadingFromCloud = value;
    }

    public static String GetStringUsingResourceName(String resourceName) {
        int rID = platformEnvironment.getCurrentActivity().getResources().getIdentifier(resourceName, "string", platformEnvironment.getCurrentActivity().getPackageName());
        if (rID == 0) {
            ASocial.LogError("Unable to find resourceID for resourceName = " + resourceName + " Will not be updating this leaderboard at this point.");
            return "";
        }
        ASocial.Log("PlayGameServicesGlu.GetStringUsingResourceName(), Found String:" + platformEnvironment.getCurrentActivity().getApplicationContext().getString(rID));
        return platformEnvironment.getCurrentActivity().getApplicationContext().getString(rID);
    }
}
