package com.skplanet.internal.dodo;

import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.os.Environment;
import android.text.TextUtils;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;

public final class dodo055 {
    private final Context _context;
    private final String _own_pkgname;
    private FileInputStream _in = null;
    private FileOutputStream _out = null;
    private boolean _opened_in = false;
    private boolean _opened_out = false;

    public dodo055(Context ctx) {
        this._context = ctx;
        this._own_pkgname = ctx.getPackageName();
    }

    public boolean openFileInput(String packageName, String filePath) {
        try {
            if (this._opened_in) {
                return false;
            }
            try {
                if (TextUtils.isEmpty(packageName) || packageName.equals(this._own_pkgname)) {
                    ApplicationInfo appInfo = this._context.getApplicationInfo();
                    this._in = new FileInputStream(new File(appInfo.dataDir, filePath));
                    this._opened_in = true;
                } else if (packageName.equals("sdcard")) {
                    String path = Environment.getExternalStorageDirectory().getAbsolutePath();
                    this._in = new FileInputStream(new File(path, filePath));
                    this._opened_in = true;
                } else {
                    Context octx = this._context.createPackageContext(packageName, 2);
                    if (octx == null) {
                        return this._opened_in;
                    }
                    this._in = octx.openFileInput(filePath);
                    this._opened_in = true;
                }
                return this._opened_in;
            } catch (IOException e) {
                e.printStackTrace();
                return this._opened_in;
            }
        } catch (Throwable th) {
            return this._opened_in;
        }
    }

    public boolean openFileOutput(String packageName, String filePath, int mode) {
        try {
            if (this._opened_out) {
                return false;
            }
            try {
                if (TextUtils.isEmpty(packageName) || packageName.equals(this._own_pkgname)) {
                    ApplicationInfo appInfo = this._context.getApplicationInfo();
                    this._out = new FileOutputStream(new File(appInfo.dataDir, filePath));
                    this._opened_out = true;
                } else if (packageName.equals("sdcard")) {
                    String path = Environment.getExternalStorageDirectory().getAbsolutePath();
                    this._out = new FileOutputStream(new File(path, filePath));
                    this._opened_out = true;
                } else {
                    Context octx = this._context.createPackageContext(packageName, 2);
                    if (octx == null) {
                        return this._opened_out;
                    }
                    this._out = octx.openFileOutput(filePath, mode);
                    this._opened_out = true;
                }
                return this._opened_out;
            } catch (IOException e) {
                e.printStackTrace();
                return this._opened_out;
            }
        } catch (Throwable th) {
            return this._opened_out;
        }
    }

    public void closeFile() {
        try {
            if (this._opened_in) {
                this._in.close();
                this._in = null;
                this._opened_in = false;
            }
            if (this._opened_out) {
                this._out.close();
                this._out = null;
                this._opened_out = false;
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    public String readFully(String encoding) {
        if (!this._opened_in) {
            return null;
        }
        String result = null;
        try {
            try {
                byte[] buffer = new byte[this._in.available()];
                this._in.read(buffer);
                if (TextUtils.isEmpty(encoding)) {
                    result = new String(buffer);
                } else {
                    result = new String(buffer, encoding);
                }
                return result;
            } catch (IOException e) {
                e.printStackTrace();
                return result;
            }
        } catch (Throwable th) {
            return result;
        }
    }

    public boolean write(String data, String encoding) {
        byte[] buffer;
        if (!this._opened_out) {
            return false;
        }
        boolean result = false;
        try {
            try {
                if (TextUtils.isEmpty(encoding)) {
                    buffer = data.getBytes();
                } else {
                    buffer = data.getBytes(encoding);
                }
                this._out.write(buffer);
                result = true;
                return true;
            } catch (IOException e) {
                e.printStackTrace();
                return result;
            }
        } catch (Throwable th) {
            return result;
        }
    }
}
