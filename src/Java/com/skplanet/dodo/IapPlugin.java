package com.skplanet.dodo;

import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.os.Bundle;
import android.widget.Toast;
import com.skplanet.internal.dodo.dodo019;
import com.skplanet.internal.dodo.dodo056;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.IOException;

public class IapPlugin {
    public static final String EXTRA_REQUEST_ID = "req.id";
    public static final String EXTRA_REQUEST_RESCODE = "req.rescode";
    public static final String EXTRA_REQUEST_RESMSG = "req.resmsg";
    public static String dataDir = null;
    private final Context mContext;
    private final Object mNative;
    private dodo056 mPluginMode;

    public interface RequestCallback {
        void onError(String str, String str2, String str3);

        void onResponse(IapResponse iapResponse);
    }

    public native Bundle sendCommandRequest(String str, RequestCallback requestCallback);

    public native Bundle sendCommandRequestTest(String str, RequestCallback requestCallback);

    public native Bundle sendPaymentRequest(String str, RequestCallback requestCallback);

    static {
        System.loadLibrary("dodo");
    }

    public static final IapPlugin getPlugin(Context ctx, String pluginMode) {
        if (pluginMode.equalsIgnoreCase("development")) {
            Toast.makeText(ctx, "개발용 서버와 연결되었습니다.", 1).show();
        }
        return new IapPlugin(ctx, pluginMode);
    }

    public void exit() {
        ((dodo019) this.mNative).exitGracefully();
    }

    private IapPlugin(Context ctx, String pluginMode) {
        this.mContext = ctx;
        this.mPluginMode = dodo056.getInstance(pluginMode);
        PackageManager mPackageManager = this.mContext.getPackageManager();
        try {
            PackageInfo mPackageInfo = mPackageManager.getPackageInfo(this.mContext.getPackageName(), 1);
            ApplicationInfo mApplicationInfo = mPackageInfo.applicationInfo;
            dataDir = mApplicationInfo.dataDir;
        } catch (PackageManager.NameNotFoundException e) {
            e.printStackTrace();
        }
        this.mNative = dodo019.dodo010(this, ctx);
    }

    public static String getAccessToken() {
        StringBuffer path = new StringBuffer();
        path.append(dataDir).append("/files/").append("iaptoken");
        StringBuffer result = new StringBuffer();
        result.append("result=");
        File tokenfile = new File(path.toString());
        int filesize = (int) tokenfile.length();
        if (tokenfile.exists() && filesize <= 1024 && filesize >= 1) {
            byte[] buffer = new byte[filesize];
            try {
                FileInputStream mFileInputStream = new FileInputStream(tokenfile);
                try {
                    while (mFileInputStream.read(buffer) != -1) {
                    }
                    String str = new String(buffer);
                    result.append(str.substring(0, (int) tokenfile.length()));
                } catch (IOException e) {
                    e.printStackTrace();
                    result.append("NULL");
                }
            } catch (FileNotFoundException e2) {
                e2.printStackTrace();
                result.append("NULL");
            }
            if (result.length() <= 0) {
                return "NULL";
            }
            return result.toString();
        }
        return "NULL";
    }
}
