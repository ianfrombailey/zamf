package com.glu.plugins.ajavatools;

import android.app.backup.BackupManager;
import android.app.backup.RestoreObserver;
import android.content.res.Resources;
import android.os.Build;

public class AJTBackup {
    private static BackupManager bm;

    public static void DataChanged() {
        AJavaTools.Log("DataChanged()");
        if (Build.VERSION.SDK_INT >= 8) {
            if (bm == null) {
                bm = new BackupManager(AJavaTools.getPlatformEnvironment().getCurrentActivity());
            }
            bm.dataChanged();
        }
    }

    public static void RequestRestore() {
        AJavaTools.Log("RequestRestore()");
        if (Build.VERSION.SDK_INT >= 8) {
            final String packageName = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageName();
            final Resources resources = AJavaTools.getPlatformEnvironment().getCurrentActivity().getApplicationContext().getResources();
            if (bm == null) {
                bm = new BackupManager(AJavaTools.getPlatformEnvironment().getCurrentActivity());
            }
            bm.requestRestore(new RestoreObserver() {
                private int totalPackages = 0;

                @Override
                public void onUpdate(int nowBeingRestored, String currentPackage) {
                    AJavaTools.Log("RestoreObserver.onUpdate( " + nowBeingRestored + ", " + currentPackage + " )");
                }

                @Override
                public void restoreFinished(int error) {
                    AJavaTools.Log("RestoreObserver.restoreFinished( " + error + " )");
                    if (error == 0 && this.totalPackages > 0) {
                        AJTUtil.RelaunchGame();
                    }
                }

                @Override
                public void restoreStarting(int numPackages) {
                    AJavaTools.Log("RestoreObserver.restoreStarting( " + numPackages + " )");
                    this.totalPackages = numPackages;
                    if (this.totalPackages > 0) {
                        AJTUI.ShowToast(resources.getString(resources.getIdentifier("string/data_restored", null, packageName)));
                    }
                }
            });
        }
    }
}
