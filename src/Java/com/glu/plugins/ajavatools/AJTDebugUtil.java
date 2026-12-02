package com.glu.plugins.ajavatools;

import android.content.pm.PackageInfo;
import android.content.pm.Signature;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.List;

public class AJTDebugUtil {
    public static void ListAllSignatures() {
        AJavaTools.Log("ListAllSignatures()");
        if (AJavaTools.TRUE_DEBUG) {
            List<PackageInfo> pl = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getInstalledPackages(1);
            for (PackageInfo p : pl) {
                try {
                    Signature[] sigs = AJavaTools.getPlatformEnvironment().getCurrentActivity().getPackageManager().getPackageInfo(p.packageName, 64).signatures;
                    for (Signature sig : sigs) {
                        AJavaTools.Log("Signature: " + p.packageName + ": " + sig.hashCode());
                    }
                } catch (Exception e) {
                }
            }
        }
    }

    public static void PullInternalData() {
        AJavaTools.Log("PullInternalData()");
        if (AJavaTools.TRUE_DEBUG) {
            File src = new File(AJavaTools.getPlatformEnvironment().getCurrentActivity().getFilesDir().getParent());
            File dst = new File(AJTGameInfo.GetExternalFilesPath() + "/../internal");
            AJavaTools.Log("Pulling: " + src);
            AJavaTools.Log("To: " + dst);
            if (src.exists()) {
                if (!dst.exists()) {
                    dst.mkdirs();
                }
                CopyFolder(src, dst);
            }
        }
    }

    public static void PushInternalData() {
        AJavaTools.Log("PushInternalData()");
        if (AJavaTools.TRUE_DEBUG) {
            File src = new File(AJTGameInfo.GetExternalFilesPath() + "/../internal");
            File dst = new File(AJavaTools.getPlatformEnvironment().getCurrentActivity().getFilesDir().getParent());
            AJavaTools.Log("Pushing: " + src);
            AJavaTools.Log("To: " + dst);
            if (src.exists()) {
                CopyFolder(src, dst);
            }
        }
    }

    private static void CopyFolder(File src, File dst) {
        try {
            if (src.isDirectory()) {
                if (!dst.exists()) {
                    dst.mkdir();
                }
                String[] files = src.list();
                for (String file : files) {
                    File srcFile = new File(src, file);
                    File dstFile = new File(dst, file);
                    CopyFolder(srcFile, dstFile);
                }
                return;
            }
            InputStream in = new FileInputStream(src);
            OutputStream out = new FileOutputStream(dst);
            byte[] buffer = new byte[1024];
            while (true) {
                int length = in.read(buffer);
                if (length > 0) {
                    out.write(buffer, 0, length);
                } else {
                    in.close();
                    out.close();
                    AJavaTools.Log("Copied: " + src);
                    AJavaTools.Log("To " + dst);
                    return;
                }
            }
        } catch (Exception e) {
            if (AJavaTools.DEBUG) {
                e.printStackTrace();
            }
        }
    }
}
