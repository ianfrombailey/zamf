package com.flurry.android;

import android.content.Context;
import android.net.Uri;
import android.os.AsyncTask;
import org.apache.http.HttpResponse;

final class ab extends AsyncTask {
    // raw AsyncTask: proguard folded the typed doInBackground into its bridge, so only the Object form exists
    private Context J;
    private String ae;
    private final String d = getClass().getSimpleName();

    @Override
    protected final Object doInBackground(Object[] objArr) {
        return g();
    }

    public ab(FlurryAds flurryAds, Context context, String str) {
        this.J = context;
        this.ae = str;
    }

    private String g() {
        for (int i = 0; i < 5; i++) {
            try {
                if (Uri.parse(this.ae).getScheme().equals("http")) {
                    if (FlurryAds.j(this.J) && !FlurryAds.k(this.J)) {
                        HttpResponse httpResponseA = bd.a(this.ae, 10000, 15000, false);
                        if (httpResponseA == null) {
                            continue;
                        } else {
                            int statusCode = httpResponseA.getStatusLine().getStatusCode();
                            if (statusCode == 200) {
                                String str = "Redirect URL found for: " + this.ae;
                                return this.ae;
                            }
                            if (statusCode >= 300 && statusCode < 400) {
                                String str2 = "NumRedirects: " + (i + 1);
                                if (httpResponseA.containsHeader("Location")) {
                                    this.ae = httpResponseA.getFirstHeader("Location").getValue();
                                }
                            } else {
                                String str3 = "Bad Response status code: " + statusCode;
                                return null;
                            }
                        }
                    } else {
                        try {
                            Thread.sleep(100L);
                        } catch (InterruptedException e) {
                            e.getMessage();
                        }
                    }
                } else {
                    if (FlurryAds.a(this.J, this.ae, "android.intent.action.VIEW")) {
                        return this.ae;
                    }
                    return null;
                }
            } catch (Throwable th) {
                th.printStackTrace();
                return null;
            }
        }
        return null;
    }
}
