package com.flurry.android;

import android.os.AsyncTask;
import java.io.DataInputStream;
import java.io.FileInputStream;

final class cm extends AsyncTask {
    // raw AsyncTask: proguard folded the typed doInBackground into its bridge, so only the Object form exists
    private FlurryAds ee;

    cm(FlurryAds flurryAds) {
        this.ee = flurryAds;
    }

    @Override
    protected final Object doInBackground(Object[] objArr) {
        return ar();
    }

    // loads the persistent file, then deletes it.
    private Void ar() {
        try {
            if (FlurryAds.a(this.ee).exists()) {
                DataInputStream dataInputStream = null;
                try {
                    dataInputStream = new DataInputStream(new FileInputStream(FlurryAds.a(this.ee)));
                    if (dataInputStream.readUnsignedShort() == 46586) {
                        this.ee.b(dataInputStream);
                    }
                } catch (Throwable th) {
                    db.b(FlurryAds.d, "Error when loading persistent file", th);
                } finally {
                    bd.a(dataInputStream);
                }
                try {
                    if (!FlurryAds.b(this.ee)) {
                        FlurryAds.a(this.ee).delete();
                    }
                } catch (Throwable th3) {
                    db.b(FlurryAds.d, "", th3);
                }
            }
        } catch (Throwable th5) {
            th5.printStackTrace();
        }
        return null;
    }
}
