package com.chartboost.sdk.impl;

import android.app.Application;
import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.os.AsyncTask;
import android.os.Build;
import android.util.Log;
import android.util.SparseArray;
import com.chartboost.sdk.Chartboost;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.io.Serializable;
import java.util.Locale;
import java.util.Map;
import org.apache.http.HttpResponse;
import org.apache.http.client.HttpClient;
import org.apache.http.client.methods.HttpPost;
import org.apache.http.conn.ClientConnectionManager;
import org.apache.http.conn.scheme.PlainSocketFactory;
import org.apache.http.conn.scheme.Scheme;
import org.apache.http.conn.scheme.SchemeRegistry;
import org.apache.http.conn.scheme.SocketFactory;
import org.apache.http.conn.ssl.SSLSocketFactory;
import org.apache.http.entity.StringEntity;
import org.apache.http.impl.client.DefaultHttpClient;
import org.apache.http.impl.conn.tsccm.ThreadSafeClientConnManager;
import org.apache.http.message.BasicHeader;
import org.apache.http.params.HttpConnectionParams;
import org.apache.http.params.HttpParams;
import org.apache.http.params.HttpProtocolParams;
import org.json.JSONArray;
import org.json.JSONObject;
import org.json.JSONTokener;

// anonymous class of j, written out because proguard renamed its fields.
class j$1 extends org.apache.http.impl.client.DefaultHttpClient {
    private final android.app.Application a;

    j$1(android.app.Application a) {
        this.a = a;
    }

    @Override
    protected ClientConnectionManager createClientConnectionManager() {
        SchemeRegistry schemeRegistry = new SchemeRegistry();
        schemeRegistry.register(new Scheme("http", PlainSocketFactory.getSocketFactory(), 80));
        schemeRegistry.register(new Scheme("https", a(), 443));
        HttpParams params = getParams();
        HttpConnectionParams.setConnectionTimeout(params, Chartboost.sharedChartboost().getTimeout());
        HttpConnectionParams.setSoTimeout(params, Chartboost.sharedChartboost().getTimeout());
        HttpProtocolParams.setUserAgent(params, j.a(this.a, HttpProtocolParams.getUserAgent(params)));
        return new ThreadSafeClientConnManager(params, schemeRegistry);
    }

    protected SocketFactory a() {
        try {
            Class<?> cls = Class.forName("android.net.SSLSessionCache");
            return (SocketFactory) Class.forName("android.net.SSLCertificateSocketFactory").getMethod("getHttpSocketFactory", Integer.TYPE, cls).invoke(null, Integer.valueOf(Chartboost.sharedChartboost().getTimeout()), cls.getConstructor(Context.class).newInstance(this.a));
        } catch (Exception e) {
            return SSLSocketFactory.getSocketFactory();
        }
    }
}
