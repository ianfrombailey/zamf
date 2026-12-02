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

public class j {
    private static int g = 0;
    private static HttpClient h = null;
    public String a;
    public c b;
    public String c;
    public SparseArray<b> d;
    public int e = 1;
    public String f = "Loading...";

    public interface c {
        void a(k kVar);

        void a(JSONObject jSONObject, k kVar);
    }

    protected static class b implements Serializable {
        final j d;

        public k a;
        public JSONObject b;
        public Integer c;

        public b(j d, k kVar, JSONObject jSONObject) {
            this.d = d;
            this.a = kVar;
            this.b = jSONObject;
        }
    }

    public j(String str, c cVar, String str2) {
        this.a = str == null ? "https://www.chartboost.com" : str;
        this.b = cVar;
        this.c = str2;
        this.d = new SparseArray<>();
    }

    public void a(k kVar) {
        if (!l.a()) {
            b(kVar);
            return;
        }
        int i = this.e;
        this.e = i + 1;
        b bVar = new b(this, kVar, null);
        bVar.c = Integer.valueOf(i);
        this.d.put(i, bVar);
        new a(this).execute(new b[]{bVar});
    }

    static void a(j jVar, k kVar) {
        jVar.b(kVar);
    }

    private void b(k kVar) {
        JSONArray jSONArray;
        if (kVar.i && this.c != null) {
            SharedPreferences sharedPreferencesA = com.chartboost.sdk.Libraries.d.a();
            String str = "CBQueuedRequests-" + this.c;
            try {
                JSONObject jSONObjectD = kVar.d();
                if (jSONObjectD != null) {
                    String string = sharedPreferencesA.getString(str, null);
                    if (string != null) {
                        try {
                            jSONArray = new JSONArray(new JSONTokener(string));
                        } catch (Exception e) {
                            Log.w("Chartboost", "Failure reading saved request list");
                            jSONArray = new JSONArray();
                        }
                    } else {
                        jSONArray = new JSONArray();
                    }
                    jSONArray.put(jSONObjectD);
                    SharedPreferences.Editor editorEdit = sharedPreferencesA.edit();
                    editorEdit.putString(str, jSONArray.toString());
                    editorEdit.commit();
                    return;
                }
                return;
            } catch (Exception e2) {
                Log.w("Chartboost", "Unable to save failed request");
                return;
            }
        }
        if (this.b != null) {
            this.b.a(kVar);
        }
    }

    public void a() {
        SharedPreferences sharedPreferencesA;
        String str;
        String string;
        if (l.a() && (string = (sharedPreferencesA = com.chartboost.sdk.Libraries.d.a()).getString((str = "CBQueuedRequests-" + this.c), null)) != null) {
            SharedPreferences.Editor editorEdit = sharedPreferencesA.edit();
            editorEdit.putString(str, null);
            editorEdit.commit();
            try {
                JSONArray jSONArray = new JSONArray(new JSONTokener(string));
                for (int i = 0; i < jSONArray.length(); i++) {
                    try {
                        k kVarA = k.a(jSONArray.getJSONObject(i));
                        if (kVarA != null) {
                            a(kVarA);
                        }
                    } catch (Exception e) {
                        Log.w("Chartboost", "Retrying request failed");
                    }
                }
            } catch (Exception e2) {
                Log.w("Chartboost", "Retrying request list failed");
            }
        }
    }

    static void a(int i) {
        g = i;
    }

    static int c() {
        return g;
    }

    protected static class a extends AsyncTask {
        final j a;

        @Override
        protected Object doInBackground(Object... objArr) {
            return a((b[]) objArr);
        }

        @Override
        protected void onPostExecute(Object obj) {
            a((b) obj);
        }

        protected a(j a) {
            this.a = a;
        }

        @Override
        protected void onPreExecute() {
        }

        protected b a(b... bVarArr) {
            int iC;
            b bVar = bVarArr[0];
            k kVar = bVar.a;
            HttpPost httpPost = new HttpPost(String.valueOf(this.a.a) + kVar.a());
            httpPost.setHeader("Content-Type", "application/json; charset=UTF-8");
            httpPost.setHeader("Accept", "application/json; charset=UTF-8");
            httpPost.setHeader("X-Chartboost-Client", "Chartboost-Android-SDK 3.1.5");
            httpPost.setHeader("X-Chartboost-API", "3.1.5");
            Map<String, String> mapC = kVar.c();
            if (mapC != null) {
                for (String str : mapC.keySet()) {
                    httpPost.setHeader(str, mapC.get(str));
                }
            }
            synchronized (this.a) {
                iC = j.c() + 1;
                j.a(iC);
            }
            HttpResponse httpResponse = null;
            try {
                if (kVar.e != null) {
                    StringEntity stringEntity = new StringEntity(kVar.e.toString());
                    stringEntity.setContentType(new BasicHeader("Content-Type", "application/json"));
                    httpPost.setEntity(stringEntity);
                } else {
                    Log.i("HTTP Request Body " + iC + " " + kVar.b, "<empty>");
                }
                httpResponse = j.b().execute(httpPost);
                int statusCode = httpResponse.getStatusLine().getStatusCode();
                if (statusCode < 300 && statusCode >= 200) {
                    BufferedReader bufferedReader = new BufferedReader(new InputStreamReader(httpResponse.getEntity().getContent(), "UTF-8"), 2048);
                    StringBuilder sb = new StringBuilder();
                    while (true) {
                        String line = bufferedReader.readLine();
                        if (line != null) {
                            sb.append(line).append("\n");
                        } else {
                            bufferedReader.close();
                            kVar.j = new JSONObject(new JSONTokener(sb.toString()));
                            httpResponse.getEntity().consumeContent();
                            return bVar;
                        }
                    }
                } else {
                    Log.w("Chartboost", "Request failed. Response code: " + statusCode + ", body: " + httpResponse);
                    httpResponse.getEntity().consumeContent();
                    return bVar;
                }
            } catch (Exception e) {
                Log.e("Chartboost", "Exception on http request: " + e.getLocalizedMessage());
                if (httpResponse != null) {
                    try {
                        if (httpResponse.getEntity() != null) {
                            httpResponse.getEntity().consumeContent();
                        }
                    } catch (Exception e2) {
                    }
                }
                return bVar;
            }
        }

        protected void a(b bVar) {
            this.a.d.remove(bVar.c.intValue());
            if (bVar.a.j != null) {
                if (this.a.b != null) {
                    this.a.b.a(bVar.a.j, bVar.a);
                    return;
                }
                return;
            }
            j.a(this.a, bVar.a);
        }
    }

    public static HttpClient b() {
        if (h != null) {
            return h;
        }
        try {
            final Application application = (Application) Chartboost.sharedChartboost().getContext().getApplicationContext();
            h = new j$1(application);
            return h;
        } catch (Exception e) {
            try {
                DefaultHttpClient defaultHttpClient = new DefaultHttpClient();
                ClientConnectionManager connectionManager = defaultHttpClient.getConnectionManager();
                HttpParams params = defaultHttpClient.getParams();
                h = new DefaultHttpClient(new ThreadSafeClientConnManager(params, connectionManager.getSchemeRegistry()), params);
                return h;
            } catch (Exception e2) {
                h = new DefaultHttpClient();
                return h;
            }
        }
    }

    static String a(Application application, String str) {
        return b(application, str);
    }

    private static String b(Application application, String str) {
        try {
            String str2 = application.getPackageManager().getPackageInfo(application.getPackageName(), 0).versionName;
            StringBuilder sb = new StringBuilder();
            sb.append(application.getPackageName());
            sb.append("/");
            sb.append(str2);
            sb.append(" (");
            sb.append("Linux; U; Android ");
            sb.append(Build.VERSION.RELEASE);
            sb.append("; ");
            sb.append(Locale.getDefault());
            sb.append("; ");
            sb.append(Build.PRODUCT);
            sb.append(")");
            if (str != null) {
                sb.append(" ");
                sb.append(str);
            }
            return sb.toString();
        } catch (PackageManager.NameNotFoundException e) {
            throw new RuntimeException(e);
        }
    }
}
