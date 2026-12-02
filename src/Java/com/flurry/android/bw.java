package com.flurry.android;

import android.content.Context;
import android.os.AsyncTask;
import android.view.ViewGroup;
import java.util.Collections;
import java.util.List;

final class bw extends AsyncTask {
    // raw AsyncTask: proguard folded the typed doInBackground into its bridge, so only the Object form exists
    private String H;
    private Context J;
    private ViewGroup ao;
    private FlurryAdSize eb;
    private boolean ec;
    private boolean ed;
    private FlurryAds ee;

    @Override
    protected final Object doInBackground(Object[] objArr) {
        return aj();
    }

    @Override
    protected final void onPostExecute(Object obj) {
        List<AdUnit> list = (List<AdUnit>) obj;
        try {
            if (this.ed && !this.ec) {
                this.ee.c(this.J, this.H);
            } else if (this.ed && this.ec) {
                this.ee.a(this.J, this.H, this.ao);
            }
        } catch (Throwable th) {
            th.printStackTrace();
        }
    }

    public bw(FlurryAds flurryAds, Context context, String str, FlurryAdSize flurryAdSize) {
        this.ee = flurryAds;
        this.J = context;
        this.H = str;
        this.eb = flurryAdSize;
    }

    public bw(FlurryAds flurryAds, Context context, String str, FlurryAdSize flurryAdSize, ViewGroup viewGroup, boolean z, boolean z2) {
        this(flurryAds, context, str, flurryAdSize);
        this.ao = viewGroup;
        this.ec = z2;
        this.ed = z;
    }

    private List<AdUnit> aj() {
        try {
            List<AdUnit> listA = this.ee.a(this.J, this.H, this.ao, false, this.eb);
            this.ee.cJ.b(listA);
            return listA;
        } catch (Throwable th) {
            th.printStackTrace();
            return Collections.emptyList();
        }
    }
}
