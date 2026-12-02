package com.glu.plugins.asocial;

import android.app.AlertDialog;
import android.app.Dialog;
import android.app.ProgressDialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.IntentSender;
import android.os.Bundle;
import com.glu.blammo.Blammo;
import com.google.android.gms.appstate.AppStateClient;
import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.common.GooglePlayServicesUtil;
import com.google.android.gms.games.GamesClient;
import com.google.android.gms.games.OnSignOutCompleteListener;
import com.google.android.gms.games.multiplayer.Invitation;
import com.google.android.gms.plus.PlusClient;
import java.util.Vector;

public abstract class BaseGameImpl implements GooglePlayServicesClient.ConnectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener, OnSignOutCompleteListener {
    public static final int CLIENT_ALL = 7;
    public static final int CLIENT_APPSTATE = 4;
    public static final int CLIENT_GAMES = 1;
    public static final int CLIENT_NONE = 0;
    public static final int CLIENT_PLUS = 2;
    private static final int RESULT_OK = -1;
    static final String SIGN_IN_ERROR_MESSAGE = "Could not sign in. Please try again.";
    static final String SIGN_IN_MESSAGE = "Signing in with Google...";
    static final String SIGN_OUT_MESSAGE = "Signing out...";
    boolean mHasSignInFailedAlreadyCalled;
    String mInvitationId;
    String[] mScopes;
    public static boolean mAutoSignIn = true;
    public static boolean mOnStopCalled = false;
    protected static boolean mBeginSignIn = false;
    public static BaseGameImpl instance = null;
    protected boolean mGamesEnabled = true;
    protected GamesClient mGamesClient = null;
    protected PlusClient mPlusClient = null;
    protected AppStateClient mAppStateClient = null;
    private ProgressDialog mConnectionProgressDialog = null;
    boolean mSignInError = false;
    private boolean mUserInitiatedSignIn = false;
    private ConnectionResult mConnectionResult = null;
    private boolean mExpectingActivityResult = false;
    protected boolean mSignedIn = false;
    int mRequestedClients = 0;
    int mConnectedClients = 0;
    int mClientCurrentlyConnecting = 0;

    protected abstract void onSignInFailed();

    protected abstract void onSignInSucceeded();

    public void onCreate(int clientsToUse) {
        instance = this;
        if (this.mGamesEnabled) {
            this.mRequestedClients = clientsToUse;
            Vector<String> scopesVector = new Vector<>();
            if ((clientsToUse & 1) != 0) {
                scopesVector.add("https://www.googleapis.com/auth/games");
            }
            if ((clientsToUse & 2) != 0) {
                scopesVector.add("https://www.googleapis.com/auth/plus.login");
            }
            if ((clientsToUse & 4) != 0) {
                scopesVector.add("https://www.googleapis.com/auth/appstate");
            }
            this.mScopes = new String[scopesVector.size()];
            scopesVector.copyInto(this.mScopes);
            if ((clientsToUse & 1) != 0) {
                ASocial.Log("onCreate: creating GamesClient");
                this.mGamesClient = new GamesClient.Builder(Blammo.instance, this, this).setGravityForPopups(49).setScopes(this.mScopes).create();
            }
            if ((clientsToUse & 2) != 0) {
                ASocial.Log("onCreate: creating GamesPlusClient");
                this.mPlusClient = new PlusClient.Builder(Blammo.instance, this, this).setScopes(this.mScopes).build();
            }
            if ((clientsToUse & 4) != 0) {
                ASocial.Log("onCreate: creating AppStateClient");
                this.mAppStateClient = new AppStateClient.Builder(Blammo.instance, this, this).setScopes(this.mScopes).create();
            }
            onStart();
        }
    }

    void startConnections() {
        this.mConnectedClients = 0;
        this.mInvitationId = null;
        connectNextClient();
    }

    public boolean IsAnyClientDisconnected() {
        if (this.mGamesClient != null && (this.mRequestedClients & 1) != 0 && !this.mGamesClient.isConnected()) {
            ASocial.Log("GamesClient is not connected!");
            return true;
        }
        if (this.mPlusClient != null && (this.mRequestedClients & 2) != 0 && !this.mPlusClient.isConnected()) {
            ASocial.Log("GPlusClient is not connected!");
            return true;
        }
        if (this.mAppStateClient != null && (this.mRequestedClients & 4) != 0 && !this.mAppStateClient.isConnected()) {
            ASocial.Log("AppStateClient is not connected!");
            return true;
        }
        return false;
    }

    void connectNextClient() {
        int pendingClients = this.mRequestedClients & (this.mConnectedClients ^ (-1));
        if (pendingClients == 0) {
            ASocial.Log("All clients now connected. Sign-in successful.");
            succeedSignIn();
            return;
        }
        if (this.mGamesClient != null && (pendingClients & 1) != 0) {
            ASocial.Log("Connecting GamesClient.");
            this.mClientCurrentlyConnecting = 1;
        } else if (this.mPlusClient != null && (pendingClients & 2) != 0) {
            ASocial.Log("Connecting PlusClient.");
            this.mClientCurrentlyConnecting = 2;
        } else if (this.mAppStateClient != null && (pendingClients & 4) != 0) {
            ASocial.Log("Connecting AppStateClient.");
            this.mClientCurrentlyConnecting = 4;
        } else {
            throw new AssertionError("Not all clients connected, yet no one is next. R=" + this.mRequestedClients + ", C=" + this.mConnectedClients);
        }
        connectCurrentClient();
    }

    void connectCurrentClient() {
        switch (this.mClientCurrentlyConnecting) {
            case 1:
                this.mGamesClient.connect();
                break;
            case 2:
                this.mPlusClient.connect();
                break;
            case 4:
                this.mAppStateClient.connect();
                break;
        }
    }

    public void reconnectClients(int whatClients) {
        ASocial.Log("BaseGameImpl.reconnectClients(" + whatClients + ")");
        if ((whatClients & 1) != 0 && this.mGamesClient != null && this.mGamesClient.isConnected()) {
            this.mConnectedClients &= -2;
            this.mGamesClient.reconnect();
        }
        if ((whatClients & 4) != 0 && this.mAppStateClient != null && this.mAppStateClient.isConnected()) {
            this.mConnectedClients &= -5;
            this.mAppStateClient.reconnect();
        }
        if ((whatClients & 2) != 0 && this.mPlusClient != null && this.mPlusClient.isConnected()) {
            this.mConnectedClients &= -3;
            this.mPlusClient.disconnect();
            this.mPlusClient.connect();
        }
    }

    protected void beginUserInitiatedSignIn() {
        if (!this.mGamesEnabled) {
            showAlert("Disabled", "Games support is disabled (mGamesEnabled == false). Remove this debug setting and try again.");
            onSignInFailed();
            return;
        }
        if (!this.mGamesClient.isConnected()) {
            mAutoSignIn = true;
            mBeginSignIn = false;
            this.mHasSignInFailedAlreadyCalled = false;
            int result = GooglePlayServicesUtil.isGooglePlayServicesAvailable(Blammo.instance);
            ASocial.Log("isGooglePlayServicesAvailable returned " + result);
            if (result != 0) {
                ASocial.Log("Google Play services not available. Show error dialog.");
                Dialog errorDialog = getErrorDialog(result);
                onSignInFailed();
                if (errorDialog != null) {
                    errorDialog.show();
                    return;
                }
                return;
            }
            this.mUserInitiatedSignIn = true;
            if (this.mConnectionResult != null) {
                ASocial.Log("beginUserInitiatedSignIn: continuing pending sign-in flow.");
                showProgressDialog(true);
                resolveConnectionResult();
            } else {
                ASocial.Log("beginUserInitiatedSignIn: starting new sign-in flow.");
                startConnections();
            }
        }
    }

    protected void onInvitedToRoom(String invitationId) {
    }

    @Override
    public void onConnectionFailed(ConnectionResult result) {
        ASocial.Log("onConnectionFailed: result " + result.getErrorCode());
        if (this.mGamesEnabled) {
            this.mConnectionResult = result;
            dismissDialog();
            if (!this.mUserInitiatedSignIn) {
                ASocial.Log("onConnectionFailed: since user didn't initiate sign-in, failing now.");
                this.mConnectionResult = result;
                onSignInFailed();
                return;
            }
            ASocial.Log("onConnectionFailed: since user initiated sign-in, trying to resolve problem.");
            if (mOnStopCalled) {
                mOnStopCalled = false;
                if (!this.mHasSignInFailedAlreadyCalled) {
                    onSignInFailed();
                    return;
                }
                return;
            }
            resolveConnectionResult();
        }
    }

    private void giveUp() {
        Dialog errorDialog;
        dismissDialog();
        if (this.mGamesEnabled) {
            ASocial.Log("giveUp: giving up on connection. " + (this.mConnectionResult == null ? "(no connection result)" : "Status code: " + this.mConnectionResult.getErrorCode()));
            if (this.mConnectionResult != null) {
                errorDialog = getErrorDialog(this.mConnectionResult.getErrorCode());
            } else {
                errorDialog = makeSignInErrorDialog(SIGN_IN_ERROR_MESSAGE);
            }
            mAutoSignIn = false;
            this.mSignInError = true;
            if (errorDialog != null) {
                errorDialog.show();
            }
            onSignInFailed();
        }
    }

    private Dialog getErrorDialog(int errorCode) {
        String userMessage;
        String logMessage;
        Dialog errorDialog;
        if (GooglePlayServicesUtil.isGooglePlayServicesAvailable(Blammo.instance) != 0 || (errorDialog = GooglePlayServicesUtil.getErrorDialog(errorCode, Blammo.instance, ASocial.RC_UNUSED, null)) == null) {
            switch (errorCode) {
                case 0:
                    userMessage = "Sign-in successful.";
                    logMessage = "SUCCESS";
                    break;
                case 1:
                    userMessage = "Cannot sign-in. Verify that Google Play services are correctly installed and try again.";
                    logMessage = "SERVICE_MISSING. Google Play services may not be installed on the device.";
                    break;
                case 2:
                    userMessage = "A newer version of Google Play services is required. Please update and try again.";
                    logMessage = "SERVICE_VERSION_UPDATE_REQUIRED. Must install newer version of Google Play services.";
                    break;
                case 3:
                    userMessage = "Cannot sign-in. Verify that Google Play services are enabled and try again.";
                    logMessage = "SERVICE_DISABLED: Google Play services may have been manually disabled.";
                    break;
                case 4:
                    userMessage = "There was an issue with sign-in.";
                    logMessage = "SIGN_IN_REQUIRED";
                    break;
                case 5:
                    userMessage = "Invalid account. Try using a different account.";
                    logMessage = "INVALID_ACCOUNT";
                    break;
                case 6:
                    userMessage = "There was a sign-in issue that could not be resolved.";
                    logMessage = "RESOLUTION_REQUIRED: Result resolution is required, but was not performed.";
                    break;
                case 7:
                    userMessage = "There was a network problem while connecting. Please check that you are online and try again later.";
                    logMessage = "NETWORK_ERROR: check connection, try again.";
                    break;
                case 8:
                    userMessage = "Internal error. Please try again later.";
                    logMessage = "INTERNAL_ERROR";
                    break;
                case 9:
                    userMessage = "Cannot sign-in. Verify that Google Play services are correctly set up and try again.";
                    logMessage = "SERVICE_INVALID. Google Play services may need to be reinstalled on device.";
                    break;
                case 10:
                    userMessage = "Application configuration problem.";
                    logMessage = "DEVELOPER_ERROR: Check package name, signing certificate, app ID.";
                    break;
                case 11:
                    userMessage = "Cannot verify application license.";
                    logMessage = "LICENSE_CHECK_FAILED: app license could not be verified.";
                    break;
                default:
                    userMessage = "An unexpected error occurred during sign-in. Try again later.";
                    logMessage = "Unexpected error: " + this.mConnectionResult.getErrorCode();
                    break;
            }
            ASocial.Log("ERROR CODE " + errorCode + ": message=" + userMessage + "; details=" + logMessage);
            if (userMessage.equals("There was an issue with sign-in.")) {
                return null;
            }
            return makeSignInErrorDialog(userMessage);
        }
        return errorDialog;
    }

    protected void showAlert(String title, String message) {
        new AlertDialog.Builder(Blammo.instance).setTitle(title).setMessage(message).setNeutralButton("OK", (DialogInterface.OnClickListener) null).create().show();
    }

    private Dialog makeSignInErrorDialog(String message) {
        return new AlertDialog.Builder(Blammo.instance).setTitle("Sign-in error").setMessage(message).setNeutralButton("OK", (DialogInterface.OnClickListener) null).create();
    }

    void resolveConnectionResult() {
        ASocial.Log("resolveConnectionResult: trying to resolve result: " + this.mConnectionResult);
        if (this.mConnectionResult.hasResolution()) {
            ASocial.Log("result has resolution. Starting it.");
            try {
                this.mExpectingActivityResult = true;
                this.mConnectionResult.startResolutionForResult(Blammo.instance, ASocial.RC_RESOLVE);
                return;
            } catch (IntentSender.SendIntentException e) {
                ASocial.Log("SendIntentException. Reconnecting.");
                connectCurrentClient();
                return;
            }
        }
        ASocial.Log("resolveConnectionResult: result has no resolution. Giving up.");
        giveUp();
    }

    protected void onActivityResult(int requestCode, int responseCode, Intent intent) {
        if (requestCode == 9001) {
            this.mExpectingActivityResult = false;
            ASocial.Log("onActivityResult, req " + requestCode + " response " + responseCode);
            if (responseCode == -1) {
                ASocial.Log("responseCode == RESULT_OK. So connecting.");
                connectCurrentClient();
            } else {
                ASocial.Log("responseCode != RESULT_OK, so not reconnecting.");
                giveUp();
            }
        }
    }

    @Override
    public void onConnected(Bundle connectionHint) {
        ASocial.Log("onConnected: connected! client=" + this.mClientCurrentlyConnecting);
        this.mConnectedClients |= this.mClientCurrentlyConnecting;
        if (this.mClientCurrentlyConnecting == 1 && connectionHint != null) {
            ASocial.Log("onConnected: connection hint provided. Checking for invite.");
            Invitation inv = (Invitation) connectionHint.getParcelable("invitation");
            if (inv != null && inv.getInvitationId() != null) {
                ASocial.Log("onConnected: connection hint has a real-time match invite!");
                ASocial.Log("Invitation ID: " + this.mInvitationId);
                this.mInvitationId = inv.getInvitationId();
                onInvitedToRoom(inv.getInvitationId());
            }
        }
        connectNextClient();
    }

    void showProgressDialog(boolean signIn) {
        String message = signIn ? SIGN_IN_MESSAGE : SIGN_OUT_MESSAGE;
        if (this.mConnectionProgressDialog == null) {
            if (Blammo.instance != null) {
                this.mConnectionProgressDialog = new ProgressDialog(Blammo.instance);
            } else {
                return;
            }
        }
        ProgressDialog progressDialog = this.mConnectionProgressDialog;
        if (message == null) {
            message = "";
        }
        progressDialog.setMessage(message);
        this.mConnectionProgressDialog.setIndeterminate(true);
        this.mConnectionProgressDialog.show();
    }

    void succeedSignIn() {
        ASocial.Log("All requested clients connected. Sign-in succeeded!");
        this.mSignedIn = true;
        this.mSignInError = false;
        mAutoSignIn = true;
        dismissDialog();
        onSignInSucceeded();
    }

    void dismissDialog() {
        if (this.mConnectionProgressDialog != null) {
            this.mConnectionProgressDialog.dismiss();
        }
        this.mConnectionProgressDialog = null;
    }

    @Override
    public void onDisconnected() {
        ASocial.Log("onDisconnected.");
        this.mConnectionResult = null;
        mAutoSignIn = false;
        this.mSignedIn = false;
        this.mSignInError = false;
        this.mInvitationId = null;
        this.mConnectedClients = 0;
        onSignInFailed();
    }

    protected void onStart() {
        ASocial.Log("onStart.");
        if (this.mExpectingActivityResult) {
            ASocial.Log("onStart: won't connect because we're expecting activity result.");
            return;
        }
        if (mBeginSignIn) {
            beginUserInitiatedSignIn();
            return;
        }
        if (!mAutoSignIn) {
            ASocial.Log("onStart: not signing in because user specifically signed out.");
        } else if (this.mGamesEnabled) {
            ASocial.Log("onStart: connecting client.");
            startConnections();
        }
    }

    void killConnections(int whatClients) {
        if ((whatClients & 1) != 0 && this.mGamesClient != null && this.mGamesClient.isConnected()) {
            this.mConnectedClients &= -2;
            this.mGamesClient.disconnect();
        }
        if ((whatClients & 2) != 0 && this.mPlusClient != null && this.mPlusClient.isConnected()) {
            this.mConnectedClients &= -3;
            this.mPlusClient.disconnect();
        }
        if ((whatClients & 4) != 0 && this.mAppStateClient != null && this.mAppStateClient.isConnected()) {
            this.mConnectedClients &= -5;
            this.mAppStateClient.disconnect();
        }
    }

    protected void onStop() {
        ASocial.Log("BaseGameImpl.onStop: ");
        killConnections(7);
        this.mSignedIn = false;
        this.mSignInError = false;
        dismissDialog();
        this.mConnectionProgressDialog = null;
        mOnStopCalled = true;
    }

    protected void onResume() {
        ASocial.Log("BaseGameImpl.OnResume()");
        if (mOnStopCalled) {
            onStart();
        }
    }

    protected void onDestroy() {
        onStop();
    }

    public void signOut() {
        if (this.mGamesEnabled && this.mGamesClient.isConnected()) {
            showProgressDialog(false);
            this.mGamesClient.signOut(this);
            this.mConnectionResult = null;
            mAutoSignIn = false;
            this.mSignedIn = false;
        }
    }

    @Override
    public void onSignOutComplete() {
        ASocial.Log("BaseGameImpl.onSignOutComplete()");
        if (this.mGamesEnabled) {
            dismissDialog();
            killConnections(7);
        }
    }
}
