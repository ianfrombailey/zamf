package com.glu.plugins.ajavatools;

import android.app.AlertDialog;
import android.content.DialogInterface;
import android.content.res.Resources;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;
import com.google.common.base.Joiner;

public class AJTUI {
    private static ProgressBar pb;
    private static AlertDialog singleAlert;

    public static void resetSingleAlert() {
        singleAlert = null;
    }

    public static void ShowToast(final String message) {
        AJavaTools.Log("ShowToast( " + message + " )");
        if (AJavaTools.getPlatformEnvironment().getCurrentActivity() != null) {
            AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    Toast toast = Toast.makeText(AJavaTools.getPlatformEnvironment().getCurrentActivity(), message, 1);
                    toast.show();
                }
            });
        }
    }

    public static void StartIndeterminateProgress(final int gravity) {
        AJavaTools.Log("StartIndeterminateProgress( " + gravity + " )");
        if (pb == null) {
            AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    AJTUI.pb = new ProgressBar(AJavaTools.getPlatformEnvironment().getCurrentActivity());
                    AJTUI.pb.setIndeterminate(true);
                    LinearLayout ll = new LinearLayout(AJavaTools.getPlatformEnvironment().getCurrentActivity());
                    ll.setGravity(gravity);
                    ll.addView(AJTUI.pb);
                    AJavaTools.getPlatformEnvironment().getCurrentActivity().getWindow().addContentView(ll, new ViewGroup.LayoutParams(AJTDeviceInfo.GetScreenWidth(), AJTDeviceInfo.GetScreenHeight()));
                }
            });
        }
    }

    public static void StopIndeterminateProgress() {
        AJavaTools.Log("StopIndeterminateProgress()");
        if (pb != null) {
            AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    try {
                        ViewGroup vg = (ViewGroup) AJTUI.pb.getParent();
                        if (vg != null) {
                            vg.removeView(AJTUI.pb);
                        }
                        AJTUI.pb = null;
                    } catch (Exception e) {
                    }
                }
            });
        }
    }

    public static void ShowAlert(String id, final String title, final String message, final String buttonPositive, final String buttonNegative, final String buttonNeutral, final DialogInterface.OnClickListener onClick, final DialogInterface.OnCancelListener onCancel) {
        AJavaTools.Log("ShowAlert( " + title + ", " + message + ", " + buttonPositive + ", " + buttonNegative + ", " + buttonNeutral + " onClickListener, onCancelListener)");
        AlertDialog a = singleAlert;
        if (a == null) {
            AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    AlertDialog.Builder adb = new AlertDialog.Builder(AJavaTools.getPlatformEnvironment().getCurrentActivity());
                    AlertDialog dialog = adb.create();
                    dialog.setTitle(title);
                    dialog.setMessage(message);
                    if (onCancel != null) {
                        dialog.setOnCancelListener(onCancel);
                    }
                    if (buttonPositive != null && !buttonPositive.equals("")) {
                        dialog.setButton(-1, buttonPositive, onClick);
                    }
                    if (buttonNegative != null && !buttonNegative.equals("")) {
                        dialog.setButton(-2, buttonNegative, onClick);
                    }
                    if (buttonNeutral != null && !buttonNeutral.equals("")) {
                        dialog.setButton(-3, buttonNeutral, onClick);
                    }
                    dialog.show();
                    AJTUI.singleAlert = dialog;
                }
            });
        }
    }

    public static void ShowAlert(final String id, final String title, final String message, final String buttonPositive, final String buttonNegative, final String buttonNeutral) {
        AJavaTools.Log("ShowAlert( " + title + ", " + message + ", " + buttonPositive + ", " + buttonNegative + ", " + buttonNeutral + " )");
        AlertDialog a = singleAlert;
        if (a == null) {
            AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    DialogInterface.OnClickListener clicklistener = new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialog, int which) {
                            AJavaTools.Log("onAlertDismissed: " + id + "( " + which + " )");
                            AJavaTools.getCallbacks().onAlertDismissed(id, which);
                            dialog.dismiss();
                            AJTUI.singleAlert = null;
                        }
                    };
                    DialogInterface.OnCancelListener cancellistener = new DialogInterface.OnCancelListener() {
                        @Override
                        public void onCancel(DialogInterface dialog) {
                            AJavaTools.Log("UnitySendMessage: " + id + "( " + DialogInterface.BUTTON_NEGATIVE + " )");
                            AJavaTools.getCallbacks().onAlertDismissed(id, -2);
                            AJTUI.singleAlert = null;
                        }
                    };
                    AlertDialog.Builder adb = new AlertDialog.Builder(AJavaTools.getPlatformEnvironment().getCurrentActivity());
                    AlertDialog dialog = adb.create();
                    dialog.setTitle(title);
                    dialog.setMessage(message);
                    dialog.setOnCancelListener(cancellistener);
                    if (buttonPositive != null && !buttonPositive.equals("")) {
                        dialog.setButton(-1, buttonPositive, clicklistener);
                    }
                    if (buttonNegative != null && !buttonNegative.equals("")) {
                        dialog.setButton(-2, buttonNegative, clicklistener);
                    }
                    if (buttonNeutral != null && !buttonNeutral.equals("")) {
                        dialog.setButton(-3, buttonNeutral, clicklistener);
                    }
                    dialog.show();
                    AJTUI.singleAlert = dialog;
                }
            });
        }
    }

    public static void SetAlertGravity(final int gravity, final int xOffset, final int yOffset) {
        String m = String.format("SetAlertGravity( %s, %s, %s )", Integer.valueOf(gravity), Integer.valueOf(xOffset), Integer.valueOf(yOffset));
        AJavaTools.Log(m);
        AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                AlertDialog a = AJTUI.singleAlert;
                if (a != null) {
                    Window w = a.getWindow();
                    WindowManager.LayoutParams lp = new WindowManager.LayoutParams();
                    lp.copyFrom(w.getAttributes());
                    lp.gravity = gravity;
                    lp.x = xOffset;
                    lp.y = yOffset;
                    w.setAttributes(lp);
                }
            }
        });
    }

    public static void SetAlertDimBehind(final boolean flag) {
        String m = String.format("SetAlertDimBehind( %s )", Boolean.valueOf(flag));
        AJavaTools.Log(m);
        AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                AlertDialog a = AJTUI.singleAlert;
                if (a != null) {
                    if (flag) {
                        a.getWindow().addFlags(2);
                    } else {
                        a.getWindow().clearFlags(2);
                    }
                }
            }
        });
    }

    public static void SetAlertModeless(final boolean flag) {
        String m = String.format("SetAlertModeless( %s )", Boolean.valueOf(flag));
        AJavaTools.Log(m);
        AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                AlertDialog a = AJTUI.singleAlert;
                if (a != null) {
                    if (flag) {
                        a.getWindow().addFlags(8);
                    } else {
                        a.getWindow().clearFlags(8);
                    }
                }
            }
        });
    }

    public static void CancelAlert() {
        AJavaTools.Log("CancelAlert()");
        AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                AlertDialog a = AJTUI.singleAlert;
                AJTUI.singleAlert = null;
                if (a != null) {
                    a.cancel();
                }
            }
        });
    }

    public static void ShowLicensingDialog(final String id, final String fullAppName) {
        AJavaTools.Log("ShowLicensingDialog( " + id + ")");
        final String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
        final Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
        AlertDialog a = singleAlert;
        if (a == null) {
            AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    DialogInterface.OnClickListener clicklistener = new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialog, int which) {
                            AJavaTools.Log("onAlertDismissed: " + id + "( " + which + " )");
                            AJavaTools.getCallbacks().onAlertDismissed(id, which);
                            dialog.dismiss();
                            AJTUI.singleAlert = null;
                        }
                    };
                    DialogInterface.OnCancelListener cancellistener = new DialogInterface.OnCancelListener() {
                        @Override
                        public void onCancel(DialogInterface dialog) {
                            AJavaTools.Log("onCancel: " + id + "( " + DialogInterface.BUTTON_NEGATIVE + " )");
                            AJavaTools.getCallbacks().onAlertDismissed(id, -2);
                            dialog.dismiss();
                            AJTUI.singleAlert = null;
                        }
                    };
                    AlertDialog.Builder adb = new AlertDialog.Builder(AJavaTools.getPlatformEnvironment().getCurrentActivity());
                    AlertDialog dialog = adb.create();
                    View scrollView = LayoutInflater.from(AJavaTools.getPlatformEnvironment().getCurrentActivity()).inflate(resources.getIdentifier("licensing_dialog", "layout", packageName), (ViewGroup) null);
                    TextView textView = (TextView) scrollView.findViewById(resources.getIdentifier("LicenseTextView", "id", packageName));
                    String[] licenses = AJTUI.GetStringArray("amiscutils_licenses", new String[]{fullAppName});
                    String finalString = Joiner.on("\n\n").join((Object[]) licenses);
                    textView.setText(finalString);
                    dialog.setTitle("Open Source Licenses");
                    dialog.setView(scrollView);
                    dialog.setOnCancelListener(cancellistener);
                    dialog.setButton(-1, "OK", clicklistener);
                    dialog.show();
                    AJTUI.singleAlert = dialog;
                }
            });
        }
    }

    public static void ShowNotificationPrompt(String id) {
        AJavaTools.Log("ShowNotificationPrompt( " + id + ")");
        String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
        Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
        ShowAlert(id, resources.getString(resources.getIdentifier("string/notification_prompt_title", null, packageName)), resources.getString(resources.getIdentifier("string/notification_prompt_message", null, packageName)), resources.getString(resources.getIdentifier("string/notification_prompt_button_yes", null, packageName)), resources.getString(resources.getIdentifier("string/notification_prompt_button_no", null, packageName)), null);
    }

    public static void ShowExitPrompt(final String id) {
        AJavaTools.Log("ShowExitPrompt( " + id);
        final String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
        final Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
        AJavaTools.getPlatformEnvironment().getCurrentActivity().runOnUiThread(new Runnable() {
            @Override
            public void run() {
                DialogInterface.OnClickListener clicklistener = new DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(DialogInterface dialog, int which) {
                        if (which == -1) {
                            AJavaTools.getPlatformEnvironment().getCurrentActivity().finish();
                            return;
                        }
                        if (id != null && !id.equals("")) {
                            AJavaTools.Log("onExitPromptDismissed " + id + "( " + which + " )");
                            AJavaTools.getCallbacks().onAlertDismissed(id, which);
                        }
                        dialog.dismiss();
                    }
                };
                DialogInterface.OnCancelListener cancellistener = new DialogInterface.OnCancelListener() {
                    @Override
                    public void onCancel(DialogInterface dialog) {
                        if (id != null && !id.equals("")) {
                            AJavaTools.Log("onAlertDismissed: " + id + "( " + DialogInterface.BUTTON_NEGATIVE + " )");
                            AJavaTools.getCallbacks().onAlertDismissed(id, -2);
                        }
                    }
                };
                AlertDialog.Builder adb = new AlertDialog.Builder(AJavaTools.getPlatformEnvironment().getCurrentActivity());
                AlertDialog dialog = adb.create();
                dialog.setTitle(resources.getString(resources.getIdentifier("string/exit_prompt_title", null, packageName)));
                dialog.setMessage(resources.getString(resources.getIdentifier("string/exit_prompt_message", null, packageName)));
                dialog.setOnCancelListener(cancellistener);
                dialog.setButton(-1, resources.getString(resources.getIdentifier("string/exit_prompt_button_exit", null, packageName)), clicklistener);
                dialog.setButton(-2, resources.getString(resources.getIdentifier("string/exit_prompt_button_cancel", null, packageName)), clicklistener);
                dialog.show();
            }
        });
    }

    public static String GetString(String key) {
        return GetString(key, null);
    }

    public static String GetString(String key, String[] replacement) {
        AJavaTools.Log("GetString( " + key + ", replacement )");
        try {
            String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
            Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
            return String.format(resources.getString(resources.getIdentifier("string/" + key, null, packageName)), replacement);
        } catch (Exception e) {
            if (AJavaTools.DEBUG) {
                e.printStackTrace();
                return key;
            }
            return key;
        }
    }

    public static String[] GetStringArray(String key, String[] replacement) {
        AJavaTools.Log("GetStringArray( " + key + ", replacement )");
        String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
        Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
        int id = resources.getIdentifier(key, "array", packageName);
        if (id == 0) {
            return new String[0];
        }
        String[] ret = resources.getStringArray(id);
        if (replacement != null && replacement.length > 0) {
            int len = ret.length;
            for (int i = 0; i < len; i++) {
                ret[i] = String.format(ret[i], replacement);
            }
            return ret;
        }
        return ret;
    }
}
