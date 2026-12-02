package com.flurry.android;

import android.os.AsyncTask;
import java.io.DataInputStream;
import java.io.FileInputStream;

final class co extends AsyncTask {
    // raw AsyncTask: proguard folded the typed doInBackground into its bridge, so only the Object form exists
    private FlurryAds ee;

    co(FlurryAds flurryAds) {
        this.ee = flurryAds;
    }

    @Override
    protected final Object doInBackground(Object[] objArr) {
        return ar();
    }

    // loads the persistent file, then deletes it.
    private Void ar() {
        try {
            if (FlurryAds.c(this.ee).exists()) {
                DataInputStream dataInputStream = null;
                try {
                    dataInputStream = new DataInputStream(new FileInputStream(FlurryAds.c(this.ee)));
                    this.ee.c(dataInputStream);
                } catch (Throwable th) {
                    db.b(FlurryAds.d, "Error when loading persistent freqCap file", th);
                } finally {
                    bd.a(dataInputStream);
                }
                try {
                    if (FlurryAds.d(this.ee)) {
                        this.ee.cM.ap();
                    } else {
                        FlurryAds.c(this.ee).delete();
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
