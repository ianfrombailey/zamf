package com.glu.blammo;

import android.app.Activity;
import android.content.DialogInterface;
import android.content.res.Resources;
import com.glu.plugins.ajavatools.AJTGameInfo;
import com.glu.plugins.ajavatools.AJTUI;
import com.glu.plugins.ajavatools.AJTUtil;
import com.glu.plugins.ajavatools.AJavaTools;
import com.glu.plugins.asocial.ASocial;
import com.glu.plugins.asocial.ASocialCallbacks;
import com.glu.plugins.asocial.ASocialPlatformEnvironment;
import com.glu.plugins.asocial.PlayGameServicesGlu;
import com.google.android.gms.games.multiplayer.realtime.Room;
import java.io.File;
import java.io.FileOutputStream;
import java.util.List;
import org.apache.commons.io.FileUtils;

// the game's side of the google play games plugin: sign in state for the native code, and the cloud save (the
// whole save file in app state key 0).
public class ASocialBlammoEnvironment implements ASocialCallbacks, ASocialPlatformEnvironment {
    public static final int CLIENT_NONE = 0;
    public static final int CLIENT_GAMES = 1;
    public static final int CLIENT_PLUS = 2;
    public static final int CLIENT_APPSTATE = 4;
    public static final int CLIENT_ALL = 7;
    private static final String saveGameFilename = "serialization_data.sav";
    public static boolean waitingForCloud = false;
    private boolean isConnected = false;

    private static native void onNativeConnectToPGS(boolean connected);

    private static native void onNativePeopleLoaded(boolean loaded);

    public ASocialBlammoEnvironment() {
        waitingForCloud = false;
    }

    @Override
    public Activity getCurrentActivity() {
        return Blammo.instance;
    }

    @Override
    public void onUserCancelledInvitingFriends() {
    }

    @Override
    public void onUserCancelledAcceptingInvites() {
    }

    @Override
    public void onPeopleLoaded(boolean b) {
        onNativePeopleLoaded(b);
    }

    @Override
    public void onConnectionFailedToPGS() {
        this.isConnected = false;
        onNativeConnectToPGS(false);
    }

    @Override
    public void onConnectedToPGS() {
        this.isConnected = true;
        onNativeConnectToPGS(true);
    }

    @Override
    public void onRoomConnected(int statusCode, Room room) {
    }

    @Override
    public void onLeftRoom(int code, String roomID) {
    }

    @Override
    public void onJoinedRoom(int statusCode, Room room) {
    }

    @Override
    public void onRoomCreated(int statusCode, Room room) {
    }

    @Override
    public void onReceivedMessage(String fileName) {
    }

    @Override
    public void onRoomCreated(String creatorId) {
    }

    @Override
    public void onConnectedToRoom(Room room) {
    }

    @Override
    public void onDisconnectedFromRoom(Room room) {
    }

    @Override
    public void onPeerDeclined(Room arg0, List<String> arg1) {
    }

    @Override
    public void onPeerInvitedToRoom(Room arg0, List<String> arg1) {
    }

    @Override
    public void onPeerJoined(Room arg0, List<String> arg1) {
    }

    @Override
    public void onPeerLeft(Room arg0, List<String> arg1) {
    }

    @Override
    public void onPeersConnected(Room arg0, List<String> arg1) {
    }

    @Override
    public void onPeersDisconnected(Room arg0, List<String> arg1) {
    }

    @Override
    public void onRoomAutoMatching(Room room) {
    }

    @Override
    public void onRoomConnecting(Room room) {
    }

    // only key 3 asks the player: the positive button keeps the cloud data, the other the local data.
    @Override
    public void onCloudConflict(final int stateKey, final String ver, final byte[] localData, final byte[] serverData) {
        if (stateKey == 3) {
            Resources resources =
                AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
            String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
            DialogInterface.OnClickListener clicklistener = new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface dialog, int which) {
                    AJavaTools.Log("resolution on click: ( " + which + " )");
                    if (which == DialogInterface.BUTTON_POSITIVE) {
                        PlayGameServicesGlu.resolveConflict(true, stateKey, ver, serverData);
                    } else {
                        PlayGameServicesGlu.resolveConflict(false, stateKey, ver, localData);
                    }
                    dialog.dismiss();
                    AJTUI.resetSingleAlert();
                }
            };
            try {
                AJTUI.ShowAlert("conflict_popup",
                    resources.getString(resources.getIdentifier("string/cloud_conflict_title", null, packageName)),
                    resources.getString(resources.getIdentifier("string/cloud_conflict_message", null, packageName))
                        + "\nLocal: " + new String(localData, "UTF-8") + "\nCloud: " + new String(serverData, "UTF-8"),
                    resources.getString(resources.getIdentifier("string/cloud_resolve_cloud", null, packageName)),
                    resources.getString(resources.getIdentifier("string/cloud_resolve_local", null, packageName)),
                    null, clicklistener, null);
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
    }

    public static void saveToCloud(String descriptor) {
        try {
            File saveFile = new File(AJTGameInfo.GetFilesPath() + "/" + saveGameFilename);
            byte[] fileBytes = FileUtils.readFileToByteArray(saveFile);
            PlayGameServicesGlu.saveToCloud(descriptor, fileBytes);
        } catch (Exception e) {
            ASocial.LogError("Unable to save to cloud!");
            e.printStackTrace();
        }
    }

    // a cloud save replaces the local save file and the game restarts on it. status 2002: nothing in the cloud.
    @Override
    public void onCloudLoadSuccess(int statusCode, int stateKey, byte[] data) {
        if (stateKey == 0 && statusCode == 0) {
            File saveFile = new File(AJTGameInfo.GetFilesPath() + "/" + saveGameFilename);
            FileOutputStream fos = null;
            try {
                fos = new FileOutputStream(saveFile);
                fos.write(data);
            } catch (Exception e) {
                ASocial.Log("Error in writing cloud save: " + e.getMessage());
                e.printStackTrace();
            } finally {
                try {
                    fos.flush();
                    fos.close();
                } catch (Exception e) {
                    ASocial.Log("Error in closing cloud save: " + e.getMessage());
                    e.printStackTrace();
                }
            }
            if (fos != null) {
                ASocial.Log("Cloud save retrieved. Relaunching Game....");
                AJTUtil.RelaunchGame();
            }
            return;
        }
        if (statusCode == 2002) {
            ASocial.Log("No cloud save data - proceeding normally");
        }
    }

    @Override
    public void onCloudLoadNoData(int statusCode, int stateKey, byte[] data) {
        waitingForCloud = false;
    }

    @Override
    public void onCloudLoadNetworkError(int statusCode, int stateKey, byte[] data) {
        waitingForCloud = false;
    }

    @Override
    public void onCloudReconnectRequired(int statusCode, int stateKey, byte[] data) {
    }

    public boolean isConnected() {
        return this.isConnected;
    }
}
