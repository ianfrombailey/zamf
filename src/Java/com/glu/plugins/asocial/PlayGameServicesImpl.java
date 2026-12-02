package com.glu.plugins.asocial;

import android.app.Dialog;
import android.app.ProgressDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import com.google.android.gms.appstate.OnStateLoadedListener;
import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesUtil;
import com.google.android.gms.games.achievement.Achievement;
import com.google.android.gms.games.achievement.AchievementBuffer;
import com.google.android.gms.games.achievement.OnAchievementsLoadedListener;
import com.google.android.gms.games.leaderboard.LeaderboardBuffer;
import com.google.android.gms.games.leaderboard.LeaderboardScoreBuffer;
import com.google.android.gms.games.leaderboard.OnLeaderboardScoresLoadedListener;
import com.google.android.gms.games.multiplayer.Invitation;
import com.google.android.gms.games.multiplayer.Participant;
import com.google.android.gms.games.multiplayer.realtime.RealTimeMessage;
import com.google.android.gms.games.multiplayer.realtime.RealTimeMessageReceivedListener;
import com.google.android.gms.games.multiplayer.realtime.RealTimeReliableMessageSentListener;
import com.google.android.gms.games.multiplayer.realtime.Room;
import com.google.android.gms.games.multiplayer.realtime.RoomConfig;
import com.google.android.gms.games.multiplayer.realtime.RoomStatusUpdateListener;
import com.google.android.gms.games.multiplayer.realtime.RoomUpdateListener;
import com.google.android.gms.plus.GooglePlusUtil;
import com.google.android.gms.plus.PlusClient;
import com.google.android.gms.plus.PlusShare;
import com.google.android.gms.plus.model.people.Person;
import com.google.android.gms.plus.model.people.PersonBuffer;
import java.io.BufferedOutputStream;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.UnsupportedEncodingException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.LinkedList;
import java.util.List;
import java.util.Queue;
import java.util.zip.GZIPInputStream;
import java.util.zip.GZIPOutputStream;
import org.apache.commons.io.IOUtils;

public class PlayGameServicesImpl extends BaseGameImpl implements OnAchievementsLoadedListener, OnLeaderboardScoresLoadedListener, OnStateLoadedListener, RealTimeMessageReceivedListener, RoomStatusUpdateListener, RoomUpdateListener, PlusClient.OnPeopleLoadedListener, RealTimeReliableMessageSentListener {
    static final int STATE_LEAVING = 2;
    static final int STATE_NOT_PLAYING = 0;
    static final int STATE_PLAYING = 1;
    private static ASocialCallbacks callbacks;
    private static ASocialPlatformEnvironment platformEnvironment;
    private HashMap<String, ArrayList<RetrievedLeaderboard>> mLeaderBoardsMap;
    private PersonBuffer mPersonBuffer;
    private HashMap<String, String> mRequestedLeaderboardIDs;
    private static PlayGameServicesImpl instance = null;
    private static ProgressDialog progressDialog = null;
    public boolean hasDisplayedWarning = false;
    String mRoomId = null;
    ArrayList<Participant> mParticipants = null;
    String mMyId = null;
    int mState = 0;
    private boolean bShowProgressDialog = false;
    private Queue<AchievementPendingUpdate> mAchievementPeningUpdate = new LinkedList();
    private Queue<byte[]> receivedMessages = null;
    private ArrayList<byte[]> backUpMessages = null;
    private Room mCurrentRoom = null;
    private byte[] cloudSaveData = null;
    private String cloudSaveIdentifier = null;
    private byte[] receivedMessage = null;
    private String resolveVersion = "";
    private ArrayList<Person> mFriendsList = null;
    private boolean isPeopleRetrivalStarted = false;
    private int mRoomVariant = -1;
    private String mpMessagesDataPath = "";
    private int fileCounter = 0;
    private String fileExtension = ".txt";

    public void Init(ASocialCallbacks cb, ASocialPlatformEnvironment pe, int clientsToUse) {
        ASocial.Log("PlayGameServicesImpl.onCreate()");
        if (instance == null) {
            callbacks = cb;
            platformEnvironment = pe;
            platformEnvironment.getCurrentActivity().getWindow().addFlags(128);
            progressDialog = new ProgressDialog(platformEnvironment.getCurrentActivity());
            progressDialog.setMessage("Please Wait...");
            progressDialog.setCancelable(false);
            progressDialog.setProgressStyle(0);
            instance = this;
            this.receivedMessages = new LinkedList();
            this.backUpMessages = new ArrayList<>();
            this.mFriendsList = new ArrayList<>();
            this.mRequestedLeaderboardIDs = new HashMap<>();
            this.mLeaderBoardsMap = new HashMap<>();
            super.onCreate(clientsToUse);
        }
    }

    public void SetMPMessageDataPath(String path) {
        ASocial.Log("PlayGameServicesImpl.SetMPMessageDataPath(" + path + ")");
        this.mpMessagesDataPath = path;
    }

    public int IsPlayGameServicesAvailable() {
        return GooglePlayServicesUtil.isGooglePlayServicesAvailable(platformEnvironment.getCurrentActivity());
    }

    public void SetWaitDialogDisplay(boolean showDialog) {
        ASocial.Log("PlayGameServicesImpl.SetWaitDialogDisplay(" + showDialog + ")");
        this.bShowProgressDialog = showDialog;
    }

    public byte[] GetReceivedMessage() {
        byte[] tmpData = this.receivedMessages.poll();
        ASocial.Log("PlayGameServicesImpl.GetReceivedMessage() data " + tmpData);
        return tmpData;
    }

    public void MPInvite(int minOpponents, int maxOpponents) {
        ASocial.Log("PlayGameServicesImpl.MPInvite(" + minOpponents + ", " + maxOpponents + ")");
        Intent intent = this.mGamesClient.getSelectPlayersIntent(minOpponents, maxOpponents);
        platformEnvironment.getCurrentActivity().startActivityForResult(intent, ASocial.RC_SELECT_PLAYERS);
        if (this.bShowProgressDialog) {
            platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    PlayGameServicesImpl.progressDialog.show();
                }
            });
        }
    }

    public void OpenMPInvitesOverlay() {
        ASocial.Log("PlayGameServicesImpl.OpenMPInvitesOverlay()");
        Intent intent = this.mGamesClient.getInvitationInboxIntent();
        platformEnvironment.getCurrentActivity().startActivityForResult(intent, 10001);
        if (this.bShowProgressDialog) {
            platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    PlayGameServicesImpl.progressDialog.show();
                }
            });
        }
    }

    public void SendMessage(byte[] msg, String participantId, boolean reliable) {
        byte[] msg2 = compress(msg);
        if (this.mState == 1 && !this.mMyId.equals(this.mMyId)) {
            if (reliable) {
                this.mGamesClient.sendReliableRealTimeMessage(this, msg2, this.mRoomId, participantId);
            } else {
                this.mGamesClient.sendUnreliableRealTimeMessage(msg2, this.mRoomId, participantId);
            }
        }
    }

    public void SendMessage(byte[] msg, boolean reliable) {
        byte[] msg2 = compress(msg);
        if (this.mState == 1) {
            for (Participant p : this.mParticipants) {
                if (!p.getParticipantId().equals(this.mMyId)) {
                    if (reliable) {
                        this.mGamesClient.sendReliableRealTimeMessage(this, msg2, this.mRoomId, p.getParticipantId());
                    } else {
                        this.mGamesClient.sendUnreliableRealTimeMessage(msg2, this.mRoomId, p.getParticipantId());
                    }
                }
            }
        }
    }

    @Override
    public void onRealTimeMessageSent(int statusCode, int tokenId, String recipientParticipantId) {
    }

    @Override
    public void onLeaderboardScoresLoaded(int statusCode, LeaderboardBuffer leaderboardBuffer, LeaderboardScoreBuffer scores) {
        ASocial.Log("PlayGameServicesImpl.onLeaderboardScoresLoaded(" + statusCode + ", " + leaderboardBuffer + ", " + scores + ")");
    }

    public void LoadTopScores(String leaderboardid, int span, int leaderboardCollection, int maxResults) {
        ASocial.Log("PlayGameServicesImpl.LoadTopScores(" + leaderboardid + ", " + span + ", " + leaderboardCollection + ", " + maxResults + ")");
        this.mRequestedLeaderboardIDs.put(GetResourceIDFromStringID(leaderboardid), leaderboardid);
        this.mGamesClient.loadTopScores(this, GetResourceIDFromStringID(leaderboardid), span, leaderboardCollection, maxResults, true);
    }

    public int GetCountForRetrievedLeaderboards(String leaderboardID) {
        ASocial.Log("PlayGameServicesImpl.GetCountForRetrievedLeaderboards(" + leaderboardID + ")");
        ArrayList<RetrievedLeaderboard> list = this.mLeaderBoardsMap.get(GetResourceIDFromStringID(leaderboardID));
        return list.size();
    }

    public String GetLeaderboardInfoForIndex(String leaderboardID, int index) {
        ASocial.Log("PlayGameServicesImpl.GetLeaderboardInfoForIndex( leaderboardid" + leaderboardID + ", " + index + ")");
        ArrayList<RetrievedLeaderboard> list = this.mLeaderBoardsMap.get(GetResourceIDFromStringID(leaderboardID));
        if (list == null) {
            return "";
        }
        StringBuilder strBldr = new StringBuilder();
        RetrievedLeaderboard rlb = list.get(index);
        strBldr.append(rlb.mLeaderboardID + "|");
        strBldr.append(rlb.mLeaderboardDisplayName + "|");
        strBldr.append(rlb.mLeaderboardSortOrder + "|");
        strBldr.append(rlb.mLeaderboardScore + "|");
        strBldr.append(rlb.mLeaderboardRank + "|");
        strBldr.append(rlb.mPlayerDisplayName + "|");
        strBldr.append(rlb.mPlayerID);
        return strBldr.toString();
    }

    public void ShareAPost(String message, String webUrl) {
        Intent shareIntent = new PlusShare.Builder(platformEnvironment.getCurrentActivity()).setType("text/plain").setText(message).setContentUrl(Uri.parse(webUrl)).getIntent();
        platformEnvironment.getCurrentActivity().startActivityForResult(shareIntent, 0);
    }

    public void InviteToInstallApp(String message, String marketUrl, String webUrl) {
        final int errorCode = GooglePlusUtil.checkGooglePlusApp(platformEnvironment.getCurrentActivity());
        if (errorCode == 0) {
            PlusShare.Builder builder = new PlusShare.Builder(platformEnvironment.getCurrentActivity(), this.mPlusClient);
            builder.addCallToAction("INSTALL_APP", Uri.parse(marketUrl), marketUrl);
            builder.setContentUrl(Uri.parse(webUrl));
            builder.setText(message);
            platformEnvironment.getCurrentActivity().startActivityForResult(builder.getIntent(), 0);
            return;
        }
        platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Dialog errorDialog = GooglePlusUtil.getErrorDialog(errorCode, PlayGameServicesImpl.platformEnvironment.getCurrentActivity(), 0);
                if (errorDialog != null) {
                    errorDialog.show();
                }
            }
        });
    }

    public boolean IsGooglePlusAppInstalled() {
        return GooglePlusUtil.checkGooglePlusApp(platformEnvironment.getCurrentActivity()) == 0;
    }

    public String GetResourceIDFromStringID(String stringID) {
        ASocial.Log("PlayGameServicesImpl.GetResourceIDFromStringID(" + stringID + ")");
        int rID = platformEnvironment.getCurrentActivity().getResources().getIdentifier(stringID, "string", platformEnvironment.getCurrentActivity().getPackageName());
        if (rID == 0) {
            ASocial.LogError("Unable to find resourceID for stringID = " + stringID + " Will not be updating this achievement at this point.");
            return "";
        }
        ASocial.Log("Found ResourceID:" + rID);
        String ret = platformEnvironment.getCurrentActivity().getApplicationContext().getString(rID);
        ASocial.Log("ResourceIDStr:" + ret);
        return ret;
    }

    public String GetResourceNameFromResourceTxt(String resName) {
        ASocial.Log("PlayGameServicesImpl.GetResourceNameFromResourceTxt(" + resName + ")");
        return this.mRequestedLeaderboardIDs.get(resName);
    }

    public void SetRoomVariant(int roomVariant) {
        ASocial.Log("PlayGameServicesImpl.SetRoomVariant(" + roomVariant + ")");
        this.mRoomVariant = roomVariant;
    }

    public String GetDisplayName() {
        ASocial.Log("PlayGameServicesImpl.GetDisplayName() my participantID = " + this.mGamesClient.getCurrentPlayer().getDisplayName());
        return this.mGamesClient.getCurrentPlayer().getDisplayName();
    }

    public String GetCurrentPlayerID() {
        ASocial.Log("PlayGameServicesImpl.GetCurrentPlayerID() my playerID = " + this.mGamesClient.getCurrentPlayerId());
        return this.mGamesClient.getCurrentPlayerId();
    }

    public String GetParticipantID() {
        ASocial.Log("PlayGameServicesImpl.GetParticipantID() my participantID = " + this.mMyId);
        return this.mMyId;
    }

    public int GetParticipantsCount() {
        ASocial.Log("PlayGameServicesImpl.GetParticipantsCount()");
        return this.mParticipants.size();
    }

    public String GetParticipantsIdAtIndex(int idx) {
        ASocial.Log("PlayGameServicesImpl.GetParticipantsIdAtIndex()");
        return this.mParticipants.get(idx).getParticipantId();
    }

    public String GetParticipantsDisplayNameAtIndex(int idx) {
        ASocial.Log("PlayGameServicesImpl.GetParticipantsDisplayNameAtIndex()");
        return this.mParticipants.get(idx).getDisplayName();
    }

    public String GetParticipantsHiResUriAtIndex(int idx) {
        ASocial.Log("PlayGameServicesImpl.GetParticipantsHiResUriAtIndex()");
        return this.mParticipants.get(idx).getHiResImageUri() != null ? this.mParticipants.get(idx).getHiResImageUri().toString() : "";
    }

    public String GetParticipantsIconImageUriAtIndex(int idx) {
        ASocial.Log("PlayGameServicesImpl.GetParticipantsIconImageUriAtIndex()");
        return this.mParticipants.get(idx).getIconImageUri() != null ? this.mParticipants.get(idx).getIconImageUri().toString() : "";
    }

    public int GetParticipantsStatusAtIndex(int idx) {
        ASocial.Log("PlayGameServicesImpl.GetParticipantsStatusAtIndex()");
        return this.mParticipants.get(idx).getStatus();
    }

    public int GetParticipantsPlacingAtIndex(int idx) {
        ASocial.LogError("PlayGameServicesImpl.GetParticipantsPlacingAtIndex() Legacy!!!");
        return -1;
    }

    public boolean GetParticipantsHasPlacingAtIndex(int idx) {
        ASocial.LogError("PlayGameServicesImpl.GetParticipantsHasPlacingAtIndex() Legacy!!!");
        return false;
    }

    public int GetParticipantsResultTypeAtIndex(int idx) {
        ASocial.LogError("PlayGameServicesImpl.GetParticipantsResultTypeAtIndex() Legacy!!!");
        return -1;
    }

    public boolean GetParticipantsHasResultAtIndex(int idx) {
        ASocial.LogError("PlayGameServicesImpl.GetParticipantsHasResultAtIndex() Legacy!!!");
        return false;
    }

    public boolean IsParticipantAtIndexConnectedToRoom(int idx) {
        ASocial.Log("PlayGameServicesImpl.IsParticipantAtIndexConnectedToRoom()");
        return false;
    }

    public boolean IsParticipantAtIndexTheRoomCreator(int idx) {
        ASocial.Log("PlayGameServicesImpl.IsParticipantAtIndexTheRoomCreator()");
        ASocial.Log("RoomCreatorID = " + this.mCurrentRoom.getCreatorId() + " PlayerID = " + this.mGamesClient.getCurrentPlayerId() + "ParticipantID = " + this.mParticipants.get(idx).getParticipantId());
        return this.mParticipants.get(idx).getParticipantId().equals(this.mCurrentRoom.getCreatorId());
    }

    public String GetRoomCreatorID() {
        ASocial.Log("PlayGameServicesImpl.GetRoomCreatorID()");
        return this.mCurrentRoom == null ? "" : this.mCurrentRoom.getCreatorId();
    }

    public void LeaveMatch() {
        ASocial.Log("PlayGameServicesImpl.LeaveMatch()");
        if (this.mState == 1) {
            ASocial.Log("Leaving match");
            if (this.bShowProgressDialog) {
                platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        PlayGameServicesImpl.progressDialog.show();
                    }
                });
            }
            this.mGamesClient.leaveRoom(this, this.mRoomId);
            this.mRoomId = null;
            this.mState = 2;
        }
    }

    public void SignIn() {
        ASocial.Log("PlayGameServicesImpl.SignIn()");
        beginUserInitiatedSignIn();
    }

    public String GetParticipantsIdFromPlayerId(String playerID) {
        ASocial.Log("PlayGameServicesImpl.GetParticipantsIdFromPlayerId()");
        if (this.mCurrentRoom != null) {
            return this.mCurrentRoom.getParticipantId(playerID);
        }
        ASocial.LogError("PlayGameServicesImpl.GetParticipantsIdFromPlayerId(), mCurrentRoom is NULL!");
        return "";
    }

    @Override
    protected void onStart() {
        ASocial.Log("PlayGameServicesImpl.onStart()");
        super.onStart();
    }

    @Override
    protected void onStop() {
        ASocial.Log("PlayGameServicesImpl.onStop()");
        if (this.mRoomId != null) {
            LeaveMatch();
        }
        super.onStop();
    }

    @Override
    protected void onResume() {
        ASocial.Log("PlayGameServicesImpl.OnResume()");
        super.onResume();
    }

    @Override
    public void onActivityResult(int requestCode, int resultCode, Intent data) {
        ASocial.Log("PlayGameServicesImpl.onActivityResult(" + requestCode + ", " + resultCode + "," + data + ")");
        super.onActivityResult(requestCode, resultCode, data);
        switch (requestCode) {
            case ASocial.RC_SELECT_PLAYERS /* 10000 */:
                handleSelectPlayersResult(resultCode, data);
                break;
            case 10001:
                handleChooseMatchResult(resultCode, data);
                break;
        }
    }

    @Override
    protected void onDestroy() {
        ASocial.Log("PlayGameServicesImpl.onDestroy()");
        super.onDestroy();
    }

    boolean sanityCheckSelectPlayersResponse(Intent data) {
        if (data == null) {
            ASocial.Log("*** select-players UI gave us null data");
            return false;
        }
        Bundle extras = data.getExtras();
        if (extras == null) {
            ASocial.Log("*** select-players UI gave us no extras");
            return false;
        }
        ArrayList<String> invitees = data.getStringArrayListExtra("players");
        if (invitees == null) {
            ASocial.Log("*** select-players UI gave us no invitee list");
            return false;
        }
        ASocial.Log("List of invitees (" + invitees.size() + " invitees)");
        for (String id : invitees) {
            ASocial.Log("  - " + id);
        }
        return true;
    }

    private void handleSelectPlayersResult(int response, Intent data) {
        Bundle autoMatchCriteria;
        platformEnvironment.getCurrentActivity();
        if (response != -1) {
            ASocial.Log("*** select players UI cancelled, " + response);
            progressDialog.dismiss();
            if (platformEnvironment.getCurrentActivity() != null) {
                callbacks.onUserCancelledInvitingFriends();
                return;
            }
            return;
        }
        ASocial.Log("Select-players UI succeeded.");
        if (!sanityCheckSelectPlayersResponse(data)) {
            showAlert("Error", "Error selecting invitees.");
            progressDialog.dismiss();
            return;
        }
        ArrayList<String> invitees = data.getStringArrayListExtra("players");
        int minAutoMatchPlayers = data.getIntExtra("min_automatch_players", 0);
        int maxAutoMatchPlayers = data.getIntExtra("max_automatch_players", 0);
        ASocial.Log("automatch players: " + minAutoMatchPlayers + " - " + maxAutoMatchPlayers);
        if (minAutoMatchPlayers > 0 || maxAutoMatchPlayers > 0) {
            autoMatchCriteria = RoomConfig.createAutoMatchCriteria(minAutoMatchPlayers, maxAutoMatchPlayers, 0L);
        } else {
            autoMatchCriteria = null;
        }
        CreateMatch(autoMatchCriteria, invitees);
    }

    public void CreateMatch(Bundle autoMatchCriteria, ArrayList<String> invitees) {
        ASocial.Log("PlayGameServicesImpl.CreateMatch(" + autoMatchCriteria + "," + invitees + ") + mRoomVariant " + this.mRoomVariant);
        RoomConfig.Builder rtmConfigBuilder = RoomConfig.builder(this);
        rtmConfigBuilder.setMessageReceivedListener(this);
        rtmConfigBuilder.setRoomStatusUpdateListener(this);
        rtmConfigBuilder.setVariant(this.mRoomVariant);
        if (invitees == null) {
            invitees = new ArrayList<>();
            if (this.bShowProgressDialog) {
                platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        PlayGameServicesImpl.progressDialog.show();
                    }
                });
            }
        }
        rtmConfigBuilder.addPlayersToInvite(invitees);
        if (autoMatchCriteria != null) {
            rtmConfigBuilder.setAutoMatchCriteria(autoMatchCriteria);
        }
        this.mGamesClient.createRoom(rtmConfigBuilder.build());
        ASocial.Log("Match created, waiting for it to be ready...");
    }

    boolean sanityCheckChooseMatchResponse(Intent data) {
        if (data == null) {
            ASocial.Log("*** select-match UI gave us null data");
            return false;
        }
        Bundle extras = data.getExtras();
        if (extras == null) {
            ASocial.Log("*** select-match UI gave us no extras");
            return false;
        }
        Invitation inv = (Invitation) extras.getParcelable("invitation");
        if (inv == null) {
            ASocial.Log("*** select-match UI gave us a null invitation");
            return false;
        }
        return true;
    }

    private void handleChooseMatchResult(int response, Intent data) {
        if (response != -1) {
            ASocial.Log("*** select match UI cancelled, " + response);
            progressDialog.dismiss();
            if (platformEnvironment.getCurrentActivity() != null) {
                callbacks.onUserCancelledAcceptingInvites();
                return;
            }
            return;
        }
        ASocial.Log("Select-match UI succeeded.");
        if (!sanityCheckChooseMatchResponse(data)) {
            showAlert("Error", "Error accepting invite.");
            progressDialog.dismiss();
            return;
        }
        Invitation inv = (Invitation) data.getExtras().getParcelable("invitation");
        ASocial.Log("Accepting match invite to match " + inv.getInvitationId());
        RoomConfig.Builder roomConfigBuilder = RoomConfig.builder(this);
        roomConfigBuilder.setInvitationIdToAccept(inv.getInvitationId()).setMessageReceivedListener(this).setRoomStatusUpdateListener(this).setSocketCommunicationEnabled(false);
        this.mGamesClient.joinRoom(roomConfigBuilder.build());
    }

    public void GetPeoplePlayingApp() {
        if (this.mGamesClient.isConnected() && !this.isPeopleRetrivalStarted) {
            ASocial.Log("PlayGameServicesImpl.GetPeoplePlayingApp");
            this.isPeopleRetrivalStarted = true;
            this.mPlusClient.loadPeople(this, 0);
        }
    }

    @Override
    public void onPeopleLoaded(ConnectionResult status, PersonBuffer personBuffer, String nextPageToken) {
        ASocial.Log("PlayGameServicesImpl.onPeopleLoaded(" + status.getErrorCode() + ", buffercount = " + personBuffer.getCount() + ", " + nextPageToken);
        if (status.getErrorCode() != 0) {
            ASocial.LogError("onPeopleLoaded return ConnectionResult status = " + status);
            if (platformEnvironment.getCurrentActivity() != null) {
                callbacks.onPeopleLoaded(false);
                return;
            }
            return;
        }
        this.mFriendsList.clear();
        for (int i = 0; i < personBuffer.getCount(); i++) {
            Person p = personBuffer.get(i);
            ASocial.Log("PlayGameServicesImpl.onPeopleLoaded() getDisplayName " + p.getDisplayName() + " NicName " + p.getNickname() + " FullName " + p.getName() + " hasAppInstalled " + p.isHasApp());
            if (p != null) {
                this.mFriendsList.add(p);
            }
        }
        ASocial.Log("PlayGameServicesImpl.onPeopleLoaded() success, Count = " + this.mFriendsList.size());
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onPeopleLoaded(true);
        }
        this.isPeopleRetrivalStarted = false;
        this.mPersonBuffer = personBuffer;
    }

    public int GetFriendsCount() {
        ASocial.Log("PlayGameServicesImpl.GetFriendsCount()");
        return this.mFriendsList.size();
    }

    public String GetFriendsIDAtIndex(int index) {
        ASocial.Log("PlayGameServicesImpl.GetFriendsIDAtIndex()");
        return this.mFriendsList.get(index).getId();
    }

    public String GetFriendsDisplayNameAtIndex(int index) {
        ASocial.Log("PlayGameServicesImpl.GetFriendsDisplayNameAtIndex()");
        return this.mFriendsList.get(index).getDisplayName();
    }

    public String GetFriendsNameAtIndex(int index) {
        ASocial.Log("PlayGameServicesImpl.GetFriendsNameAtIndex()");
        Person.Name name = this.mFriendsList.get(index).getName();
        return name != null ? name.getFormatted() : "";
    }

    public boolean GetFriendsisHasAppAtIndex(int index) {
        ASocial.Log("PlayGameServicesImpl.GetFriendsisHasAppAtIndex()");
        return this.mFriendsList.get(index).isHasApp();
    }

    public void ClosePersonBuffer() {
        ASocial.Log("PlayGameServicesImpl.ClosePersonBuffer()");
        if (this.mPersonBuffer != null) {
            this.mPersonBuffer.close();
        }
    }

    @Override
    public void onAchievementsLoaded(int arg0, AchievementBuffer arg1) {
        if (arg0 == 0) {
            ASocial.Log("PlayGameServicesImpl.onAchievementsLoaded() Success");
            while (true) {
                AchievementPendingUpdate item = this.mAchievementPeningUpdate.poll();
                if (item == null) {
                    break;
                }
                for (int i = 0; i < arg1.getCount(); i++) {
                    Achievement achievement = arg1.get(i);
                    if (achievement.getAchievementId().equals(item.mAchievementID)) {
                        if (achievement.getType() == 1) {
                            int totalSteps = achievement.getTotalSteps();
                            int stepsToIncrement = Math.min(((int) ((totalSteps * item.mProgressPercent) / 100.0f)) - achievement.getCurrentSteps(), totalSteps - achievement.getCurrentSteps());
                            if (stepsToIncrement > 0) {
                                ASocial.Log("PlayGameServicesImpl.onAchievementsLoaded() Incrementing AchievmentID " + item.mAchievementID + " By " + stepsToIncrement);
                                this.mGamesClient.incrementAchievement(item.mAchievementID, stepsToIncrement);
                            } else {
                                ASocial.Log("PlayGameServicesImpl.onAchievementsLoaded() not incrementing achievementID " + item.mAchievementID + " as stepsToIncrement = " + stepsToIncrement + " and totalSteps = " + totalSteps);
                            }
                        } else {
                            this.mGamesClient.unlockAchievement(achievement.getAchievementId());
                        }
                    }
                }
            }
        } else {
            ASocial.Log("PlayGameServicesImpl.onAchievementsLoaded(). Error while trying to LoadAchievements : ErrorCode = " + arg0);
        }
        arg1.close();
    }

    public void LoadAchievementsAndIncrementAchievement(String achievementID, float progressPercent) {
        ASocial.Log("PlayGameServicesImpl.LoadAchievementsAndIncrementAchievement(" + achievementID + "," + progressPercent + ")");
        if (this.mGamesClient != null && progressPercent > 0.0f) {
            ASocial.Log("Seding achievement " + achievementID);
            AchievementPendingUpdate item = new AchievementPendingUpdate(achievementID, progressPercent);
            this.mAchievementPeningUpdate.offer(item);
            this.mGamesClient.loadAchievements(this);
        }
    }

    public void onShowAchievementsRequested() {
        ASocial.Log("PlayGameServicesImpl.onShowAchievementsRequested()");
        platformEnvironment.getCurrentActivity().startActivityForResult(this.mGamesClient.getAchievementsIntent(), ASocial.RC_UNUSED);
    }

    public void onShowLeaderboardsRequested() {
        ASocial.Log("PlayGameServicesImpl.onShowLeaderboardsRequested()");
        platformEnvironment.getCurrentActivity().startActivityForResult(this.mGamesClient.getAllLeaderboardsIntent(), ASocial.RC_UNUSED);
    }

    @Override
    protected void onSignInFailed() {
        ASocial.Log("PlayGameServicesImpl.onSignInFailed()");
        if (platformEnvironment.getCurrentActivity() != null) {
            this.mHasSignInFailedAlreadyCalled = true;
            progressDialog.dismiss();
            callbacks.onConnectionFailedToPGS();
        }
    }

    @Override
    protected void onSignInSucceeded() {
        ASocial.Log("PlayGameServicesImpl.onSignInSucceeded()");
        this.hasDisplayedWarning = false;
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onConnectedToPGS();
        }
    }

    @Override
    public void onInvitedToRoom(String invitationId) {
        ASocial.Log("PlayGameServicesImpl.onInvitedToRoom(). Accepting (via notification) invite to match " + invitationId);
        progressDialog.dismiss();
        RoomConfig.Builder roomConfigBuilder = RoomConfig.builder(this);
        roomConfigBuilder.setInvitationIdToAccept(invitationId).setMessageReceivedListener(this).setRoomStatusUpdateListener(this).setSocketCommunicationEnabled(false);
        this.mGamesClient.joinRoom(roomConfigBuilder.build());
    }

    @Override
    public void onRoomConnected(int statusCode, Room room) {
        ASocial.Log("PlayGameServicesImpl.onRoomConnected(" + statusCode + ", " + room + ")");
        progressDialog.dismiss();
        this.mCurrentRoom = room;
        if (room == null) {
            throw new AssertionError("room == null in onRTMConnecting.");
        }
        if (statusCode != 0) {
            ASocial.Log("Error: onRoomConnected, statusCode " + statusCode);
            return;
        }
        this.mRoomId = room.getRoomId();
        this.mParticipants = room.getParticipants();
        this.mMyId = room.getParticipantId(this.mGamesClient.getCurrentPlayerId());
        this.fileCounter = 0;
        ASocial.Log("Room ID: " + this.mRoomId);
        ASocial.Log("Participants, count " + this.mParticipants.size());
        for (Participant p : this.mParticipants) {
            ASocial.Log(" - " + p.getDisplayName() + ", id " + p.getParticipantId());
        }
        ASocial.Log("My ID " + this.mMyId);
        ASocial.Log("<< MATCH READY! >>");
        this.mState = 1;
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onRoomConnected(statusCode, room);
        }
    }

    @Override
    public void onLeftRoom(int code, String roomID) {
        ASocial.Log("PlayGameServicesImpl.onRealTimeMatchLeft(" + code + ", " + roomID + ")");
        this.mState = 0;
        this.mCurrentRoom = null;
        progressDialog.dismiss();
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onLeftRoom(code, roomID);
        }
    }

    @Override
    public void onRealTimeMessageReceived(RealTimeMessage rtm) {
        ASocial.Log("PlayGameServicesImpl.onRealTimeMessageReceived()" + rtm.getMessageData());
        if (this.fileCounter > 500) {
            this.fileCounter = 0;
        }
        String fileName = this.mpMessagesDataPath + this.fileCounter++ + this.fileExtension;
        write(decompress(rtm.getMessageData()), fileName);
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onReceivedMessage(fileName);
        }
    }

    @Override
    public void onJoinedRoom(int statusCode, Room room) {
        ASocial.Log("onJoinedRoom(" + statusCode + ", " + room + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onJoinedRoom(statusCode, room);
        }
    }

    @Override
    public void onRoomCreated(int statusCode, Room room) {
        ASocial.Log("onRoomCreated(" + statusCode + ", " + room + ")");
        if (room == null) {
            callbacks.onRoomCreated(statusCode, room);
            return;
        }
        this.mCurrentRoom = room;
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onRoomCreated(statusCode, room);
        }
    }

    @Override
    public void onConnectedToRoom(Room room) {
        ASocial.Log("onConnectedToRoom(" + room + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onConnectedToRoom(room);
        }
    }

    @Override
    public void onDisconnectedFromRoom(Room room) {
        ASocial.Log("onDisconnectedToRoom()");
        this.mState = 0;
        this.mCurrentRoom = null;
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onDisconnectedFromRoom(room);
        }
    }

    @Override
    public void onPeerDeclined(Room arg0, List<String> arg1) {
        ASocial.Log("onPeerDeclined(" + arg0 + ", " + arg1 + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onPeerDeclined(arg0, arg1);
        }
    }

    @Override
    public void onPeerInvitedToRoom(Room arg0, List<String> arg1) {
        ASocial.Log("onPeerInvitedToRoom(" + arg0 + ", " + arg1 + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onPeerInvitedToRoom(arg0, arg1);
        }
    }

    @Override
    public void onPeerJoined(Room arg0, List<String> arg1) {
        ASocial.Log("onPeerJoined(" + arg0 + ", " + arg1 + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onPeerJoined(arg0, arg1);
        }
    }

    @Override
    public void onPeerLeft(Room arg0, List<String> arg1) {
        ASocial.Log("onPeerLeft(" + arg0 + ", " + arg1 + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onPeerLeft(arg0, arg1);
        }
    }

    @Override
    public void onPeersConnected(Room arg0, List<String> arg1) {
        ASocial.Log("onPeersConnected(" + arg0 + ", " + arg1 + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onPeersConnected(arg0, arg1);
        }
    }

    @Override
    public void onPeersDisconnected(Room arg0, List<String> arg1) {
        ASocial.Log("onPeersDisconnected(" + arg0 + ", " + arg1 + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onPeersDisconnected(arg0, arg1);
        }
    }

    @Override
    public void onRoomAutoMatching(Room room) {
        ASocial.Log("onRoomAutoMatching(" + room + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onRoomAutoMatching(room);
        }
    }

    @Override
    public void onRoomConnecting(Room room) {
        ASocial.Log("onRoomConnecting(" + room + ")");
        if (platformEnvironment.getCurrentActivity() != null) {
            callbacks.onRoomConnecting(room);
        }
    }

    public boolean IsGamesClientConnected() {
        ASocial.Log("PlayGameServicesImpl.IsGamesClientConnected");
        return this.mGamesClient.isConnected();
    }

    public boolean IsAppStateClientConnected() {
        ASocial.Log("PlayGameServicesImpl.IsAppStateClientConnected");
        return this.mAppStateClient.isConnected();
    }

    public boolean IsGooglePlusClientConnected() {
        ASocial.Log("PlayGameServicesImpl.IsGooglePlusClientConnected");
        return this.mPlusClient.isConnected();
    }

    public void loadFromCloud() {
        ASocial.Log("PlayGameServicesImpl.loadFromCloud()");
        if (this.mAppStateClient.isConnected()) {
            PlayGameServicesGlu.setIsLoadingFromCloud(true);
            this.mAppStateClient.loadState(this, 3);
        }
    }

    public void saveToCloud(String identifier) {
        ASocial.Log("PlayGameServicesImpl.saveToCloud()");
        if (this.mAppStateClient.isConnected()) {
            this.mAppStateClient.updateStateImmediate(this, 3, identifier.getBytes());
        }
    }

    public void saveToCloud(byte[] data) {
        ASocial.Log("PlayGameServicesImpl.saveToCloud()");
        if (this.mAppStateClient.isConnected()) {
            this.mAppStateClient.updateState(0, data);
            PlayGameServicesGlu.setIsSavingToCloud(false);
            PlayGameServicesGlu.resetDataToPushToCloud();
        }
    }

    public void resolveConflict(boolean serverResolve, int stateKey, String ver, byte[] data) {
        ASocial.Log("PGSImpl resolveConflict( " + stateKey + ", " + ver + " byte[]");
        if (stateKey == 3) {
            this.mAppStateClient.resolveState(this, stateKey, ver, data);
            if (serverResolve) {
                PlayGameServicesGlu.setIsLoadingFromCloud(true);
                this.mAppStateClient.loadState(this, 0);
            } else {
                saveToCloud(PlayGameServicesGlu.getDataToPushToCloud());
            }
        }
    }

    @Override
    public void onStateConflict(int stateKey, String ver, byte[] localData, byte[] serverData) {
        ASocial.LogError("PlayGameServicesImpl.onStateConflict(" + stateKey + ", " + ver + ")");
        if (stateKey == 3) {
            callbacks.onCloudConflict(stateKey, ver, localData, serverData);
        } else if (stateKey == 0) {
            this.mAppStateClient.resolveState(this, stateKey, ver, localData);
        }
    }

    @Override
    public void onStateLoaded(int statusCode, int stateKey, byte[] data) {
        ASocial.Log("onStateLoaded() statusCode " + statusCode + " stateKey = " + stateKey);
        if (stateKey == 3) {
            switch (statusCode) {
                case 0:
                    try {
                        ASocial.Log("onStateLoaded(STATUS_OK) - id: " + new String(data, "UTF-8"));
                    } catch (UnsupportedEncodingException e) {
                        e.printStackTrace();
                    }
                    if (PlayGameServicesGlu.isSavingToCloud()) {
                        PlayGameServicesGlu.onSaveIdentifierSuccess();
                    } else if (PlayGameServicesGlu.isLoadingFromCloud()) {
                        this.mAppStateClient.loadState(this, 0);
                    }
                    break;
                case 2:
                    ASocial.Log("Reconnection required. Reconnecting.");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudReconnectRequired(statusCode, stateKey, data);
                    }
                    reconnectClients(4);
                    break;
                case 3:
                    ASocial.Log("Can't load recent progress Your most recent game progress could not be loaded. However, you can continue to play normally and any new progress will be automatically synchronized once a connection is available.");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudLoadNetworkError(statusCode, stateKey, data);
                    }
                    break;
                case 4:
                    ASocial.Log("Can't load your progress Your game progress can't be loaded at the moment. You can play normally and any progress you make will be automatically synchronized once a connection is available.");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudLoadNoData(statusCode, stateKey, data);
                    }
                    break;
                case 2002 /* 2002 */:
                    ASocial.Log("onStateLoaded(IDENTIFIER_STATE_KEY) statusCode = STATUS_STATE_KEY_NOT_FOUND");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudLoadSuccess(statusCode, stateKey, null);
                    }
                    break;
                default:
                    ASocial.LogError("Error (#" + statusCode + ") while loading from cloud.");
                    break;
            }
        }
        if (stateKey == 0) {
            switch (statusCode) {
                case 0:
                    ASocial.Log("onStateLoaded(DATA_STATE_KEY) statusCode = STATUS_OK");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        PlayGameServicesGlu.setIsLoadingFromCloud(false);
                        callbacks.onCloudLoadSuccess(statusCode, stateKey, data);
                    }
                    break;
                case 2:
                    ASocial.Log("Reconnection required. Reconnecting.");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudReconnectRequired(statusCode, stateKey, data);
                    }
                    reconnectClients(4);
                    break;
                case 3:
                    ASocial.Log("Can't load recent progress Your most recent game progress could not be loaded. However, you can continue to play normally and any new progress will be automatically synchronized once a connection is available.");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudLoadNetworkError(statusCode, stateKey, data);
                    }
                    break;
                case 4:
                    ASocial.Log("Can't load your progress Your game progress can't be loaded at the moment. You can play normally and any progress you make will be automatically synchronized once a connection is available.");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudLoadNoData(statusCode, stateKey, data);
                    }
                    break;
                case 2002 /* 2002 */:
                    ASocial.Log("onStateLoaded(DATA_STATE_KEY) statusCode = STATUS_STATE_KEY_NOT_FOUND");
                    if (platformEnvironment.getCurrentActivity() != null) {
                        callbacks.onCloudLoadSuccess(statusCode, stateKey, data);
                    }
                    break;
                default:
                    ASocial.LogError("Error (#" + statusCode + ") while loading from cloud.");
                    break;
            }
        }
    }

    void write(byte[] aInput, String aOutputFileName) {
        ASocial.Log("Writing binary file to " + aOutputFileName);
        try {
            OutputStream output = null;
            try {
                output = new BufferedOutputStream(new FileOutputStream(aOutputFileName));
                output.write(aInput);
            } finally {
                output.close();
            }
        } catch (FileNotFoundException ex) {
            ASocial.LogError("File not found.");
        } catch (IOException ex) {
            ASocial.LogError(ex.toString());
        }
    }

    public static byte[] compress(byte[] content) {
        ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
        try {
            GZIPOutputStream gzipOutputStream = new GZIPOutputStream(byteArrayOutputStream);
            gzipOutputStream.write(content);
            gzipOutputStream.close();
            ASocial.Log("Original size " + content.length + " Compressed size " + byteArrayOutputStream.size() + "Compression ratio " + ((1.0f * content.length) / byteArrayOutputStream.size()));
            return byteArrayOutputStream.toByteArray();
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }

    public static byte[] decompress(byte[] contentBytes) {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        try {
            IOUtils.copy(new GZIPInputStream(new ByteArrayInputStream(contentBytes)), out);
            return out.toByteArray();
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }
}
