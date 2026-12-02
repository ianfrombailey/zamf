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

public class m {
    public a a;

    public interface a {
        void a(String str);
    }

    public m(a aVar) {
        this.a = aVar;
    }

    public void a(final String str, final Context context) {
        try {
            String scheme = new URI(str).getScheme();
            if (scheme != null) {
                if (!scheme.equals("http") && !scheme.equals("https")) {
                    b(str, context);
                } else {
                    new m$1(this, str, context).execute(new Void[0]);
                }
            }
        } catch (URISyntaxException e) {
        }
    }

    static void a(m mVar, String str, Context context) {
        mVar.b(str, context);
    }

    private void b(String str, Context context) {
        if (this.a != null) {
            this.a.a(str);
        }
        if (context == null) {
            context = Chartboost.sharedChartboost().getContext();
        }
        if (context != null) {
            try {
                Intent intent = new Intent("android.intent.action.VIEW");
                if (!(context instanceof Activity)) {
                    intent.addFlags(268435456);
                }
                intent.setData(Uri.parse(str));
                context.startActivity(intent);
            } catch (Exception e) {
                try {
                    if (str.startsWith("market://")) {
                        String str2 = "http://market.android.com/" + str.substring(9);
                        Intent intent2 = new Intent("android.intent.action.VIEW");
                        if (!(context instanceof Activity)) {
                            intent2.addFlags(268435456);
                        }
                        intent2.setData(Uri.parse(str2));
                        context.startActivity(intent2);
                    }
                } catch (Exception e2) {
                }
            }
        }
    }
}
