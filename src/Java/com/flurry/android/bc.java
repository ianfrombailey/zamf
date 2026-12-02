package com.flurry.android;

import java.io.File;

final class bc {
    private static String d = "FlurryAgent";

    private bc() {
    }

    static boolean b(File file) {
        if (file == null) {
            return false;
        }
        File parentFile = file.getParentFile();
        if (!parentFile.mkdirs() && !parentFile.exists()) {
            db.d(d, "Unable to create persistent dir: " + parentFile);
            return false;
        }
        return true;
    }
}
