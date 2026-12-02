package com.flurry.android;

import java.io.File;
import java.io.FileOutputStream;
import java.util.List;
import java.util.Map;

final class cj extends bk {
    private String eE;
    private InstallReceiver eF;

    cj(InstallReceiver installReceiver, String str) {
        this.eF = installReceiver;
        this.eE = str;
    }

    // saves the referrer and logs what it parses to.
    @Override
    public final void a() {
        FileOutputStream fileOutputStream = null;
        try {
            File parentFile = InstallReceiver.a(this.eF).getParentFile();
            String str = "dir is..." + parentFile.toString();
            if (!parentFile.mkdirs() && !parentFile.exists()) {
                db.d("InstallReceiver", "Unable to create persistent dir: " + parentFile);
                return;
            }
            fileOutputStream = new FileOutputStream(InstallReceiver.a(this.eF));
            fileOutputStream.write(this.eE.getBytes());
            for (Map.Entry<String, List<String>> entry : InstallReceiver.e(InstallReceiver.c(InstallReceiver.a(this.eF))).entrySet()) {
                String str2 = "entry: " + entry.getKey() + "=" + entry.getValue();
            }
        } catch (Throwable th) {
            db.b("InstallReceiver", "", th);
        } finally {
            bd.a(fileOutputStream);
        }
    }
}
