package com.chartboost.sdk.impl;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.AsyncTask;
import com.chartboost.sdk.Chartboost;
import java.net.HttpURLConnection;
import java.net.URI;
import java.net.URISyntaxException;
import java.net.URL;

// anonymous class of m, written out because proguard renamed its fields.
class m$1 extends android.os.AsyncTask {
    final m a;
    private final String b;
    private final android.content.Context c;

    m$1(m a, String b, android.content.Context c) {
        this.a = a;
        this.b = b;
        this.c = c;
    }

    @Override
    public Object doInBackground(Object... objArr) {
        return a((Void[]) objArr);
    }

    @Override
    public void onPostExecute(Object obj) {
        a((String) obj);
    }

    // where the url redirects to (the Location header), the url itself without one
    public String a(Void... voidArr) {
        HttpURLConnection httpURLConnection = null;
        try {
            httpURLConnection = (HttpURLConnection) new URL(this.b).openConnection();
            httpURLConnection.setInstanceFollowRedirects(false);
            String headerField = httpURLConnection.getHeaderField("Location");
            if (headerField == null) {
                headerField = this.b;
            }
            return headerField;
        } catch (Exception e) {
            return null;
        } finally {
            if (httpURLConnection != null) {
                httpURLConnection.disconnect();
            }
        }
    }

    public void a(String str2) {
        m.a(this.a, str2, this.c);
    }
}
