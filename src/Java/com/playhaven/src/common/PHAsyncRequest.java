package com.playhaven.src.common;

import android.net.Uri;
import android.os.AsyncTask;
import android.util.Base64;
import com.playhaven.src.utils.PHStringUtil;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.Hashtable;
import java.util.Map;
import org.apache.http.HttpEntity;
import org.apache.http.HttpResponse;
import org.apache.http.HttpVersion;
import org.apache.http.NameValuePair;
import org.apache.http.client.entity.UrlEncodedFormEntity;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.client.methods.HttpPost;
import org.apache.http.client.methods.HttpUriRequest;
import org.apache.http.client.params.HttpClientParams;
import org.apache.http.conn.scheme.Scheme;
import org.apache.http.conn.scheme.SchemeRegistry;
import org.apache.http.impl.client.DefaultHttpClient;
import org.apache.http.impl.client.DefaultRedirectHandler;
import org.apache.http.message.BasicNameValuePair;
import org.apache.http.params.BasicHttpParams;
import org.apache.http.params.HttpParams;
import org.apache.http.protocol.HttpContext;

public class PHAsyncRequest extends AsyncTask<Uri, Integer, ByteBuffer> {
    public static final int INFINITE_REDIRECTS = Integer.MAX_VALUE;
    private Delegate delegate;
    private boolean isDownloading;
    private Exception lastError;
    public HttpParams params;
    private String password;
    private long requestStart;
    private int responseCode;
    public Uri url;
    private String username;
    private ArrayList<NameValuePair> postParams = new ArrayList<>();
    private PHHttpConn client = new PHHttpConn();
    public RequestType request_type = RequestType.Get;

    public interface Delegate {
        void requestFailed(Exception exc);

        void requestFinished(ByteBuffer byteBuffer, int i);
    }

    public static class PHHttpConn {
        private HttpUriRequest cur_request;
        private String password;
        private String username;
        private int max_redirects = PHAsyncRequest.INFINITE_REDIRECTS;
        private PHSchemeRegistry mSchemeReg = new PHSchemeRegistry();
        private int totalRedirects = 0;
        private ArrayList<String> redirectUrls = new ArrayList<>();
        protected DefaultHttpClient client = new DefaultHttpClient(enableRedirecting(null));

        private class PHRedirectHandler extends DefaultRedirectHandler {
            private PHRedirectHandler() {
            }

            @Override
            public boolean isRedirectRequested(HttpResponse httpResponse, HttpContext httpContext) {
                return PHHttpConn.this.shouldRedirect(httpResponse);
            }
        }

        public static class PHSchemeRegistry {
            private SchemeRegistry schemeReg = new SchemeRegistry();

            public Scheme get(String str) {
                return this.schemeReg.get(str);
            }
        }

        public PHHttpConn() {
            this.client.setRedirectHandler(new PHRedirectHandler());
        }

        private HttpParams enableRedirecting(HttpParams httpParams) {
            if (httpParams == null) {
                httpParams = new BasicHttpParams();
            }
            httpParams.setParameter("http.protocol.version", HttpVersion.HTTP_1_1);
            httpParams.setBooleanParameter("http.protocol.allow-circular-redirects", true);
            HttpClientParams.setRedirecting(httpParams, true);
            return httpParams;
        }

        public void addRedirectUrl(String str) {
            this.redirectUrls.add(str);
        }

        public void clearRedirects() {
            this.redirectUrls.clear();
        }

        public HttpUriRequest getCurrentRequest() {
            return this.cur_request;
        }

        public DefaultHttpClient getHTTPClient() {
            return this.client;
        }

        public String getLastRedirect() {
            if (this.redirectUrls.size() == 0) {
                return null;
            }
            return this.redirectUrls.get(this.redirectUrls.size() - 1);
        }

        public int getMaxRedirects() {
            return this.max_redirects;
        }

        public String getPassword() {
            return this.password;
        }

        public String getUsername() {
            return this.username;
        }

        public boolean isRedirectResponse(int i) {
            return i >= 300 && i <= 307;
        }

        public void setMaxRedirect(int i) {
            this.max_redirects = i;
        }

        public void setPassword(String str) {
            this.password = str;
        }

        public void setSchemeRegistry(PHSchemeRegistry pHSchemeRegistry) {
            this.mSchemeReg = pHSchemeRegistry;
        }

        public void setUsername(String str) {
            this.username = str;
        }

        public boolean shouldRedirect(HttpResponse httpResponse) {
            String value;
            Uri uri;
            if (!isRedirectResponse(httpResponse.getStatusLine().getStatusCode()) || httpResponse.getHeaders("Location").length == 0 || (value = httpResponse.getHeaders("Location")[0].getValue()) == null || (uri = Uri.parse(value)) == null || uri.getScheme() == null || uri.getPath() == null) {
                return false;
            }
            addRedirectUrl(uri.toString());
            if (this.mSchemeReg.get(uri.getScheme()) == null) {
                return false;
            }
            int i = this.totalRedirects + 1;
            this.totalRedirects = i;
            return i <= this.max_redirects;
        }

        public HttpResponse start(HttpUriRequest httpUriRequest) throws IOException {
            this.cur_request = httpUriRequest;
            this.totalRedirects = 0;
            clearRedirects();
            if (this.username != null && this.password != null) {
                httpUriRequest.setHeader("Authorization", String.format("Basic %s", Base64.encodeToString((this.username + ":" + this.password).getBytes(), 10)));
            }
            return this.client.execute(httpUriRequest);
        }
    }

    public enum RequestType {
        Post,
        Get,
        Put,
        Delete
    }

    public PHAsyncRequest(Delegate delegate) {
        this.delegate = delegate;
    }

    // one request to the first url (or the redirect target); the body as a buffer, null when cancelled or failed.
    private ByteBuffer execRequest(Uri... uriArr) {
        ByteBuffer buffer = null;
        this.responseCode = -1;
        this.lastError = null;
        synchronized (this) {
            try {
                this.isDownloading = true;
                this.requestStart = System.currentTimeMillis();
                this.client.clearRedirects();
                if (uriArr.length > 0) {
                    Uri url = uriArr[0];
                    if (!url.equals(this.url) && this.url != null) {
                        url = this.url;
                    }
                    try {
                        if (isCancelled()) {
                            return null;
                        }
                        String string = url.toString();
                        HttpResponse response;
                        if (this.request_type == RequestType.Post) {
                            HttpPost httpPost = new HttpPost(string);
                            httpPost.setEntity(new UrlEncodedFormEntity(this.postParams));
                            response = this.client.start(httpPost);
                        } else if (this.request_type == RequestType.Get) {
                            response = this.client.start(new HttpGet(string));
                        } else {
                            response = this.client.start(new HttpGet(string));
                        }
                        HttpEntity entity = response.getEntity();
                        this.responseCode = response.getStatusLine().getStatusCode();
                        if (this.responseCode == 302 && getLastRedirectURL() != null) {
                            this.responseCode = 200;
                        }
                        if (isCancelled()) {
                            return null;
                        }
                        if (entity != null) {
                            InputStream content = entity.getContent();
                            buffer = readStream(content);
                            content.close();
                        }
                    } catch (IOException e) {
                        this.lastError = e;
                    }
                }
            } catch (Exception e) {
                PHCrashReport.reportCrash(e, "PHAsyncRequest - doInBackground", PHCrashReport.Urgency.critical);
            }
        }
        return buffer;
    }

    private static ByteBuffer readStream(InputStream inputStream) throws IOException {
        ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
        byte[] bArr = new byte[1024];
        while (true) {
            int i = inputStream.read(bArr);
            if (i == -1) {
                byteArrayOutputStream.flush();
                return ByteBuffer.wrap(byteArrayOutputStream.toByteArray());
            }
            byteArrayOutputStream.write(bArr, 0, i);
        }
    }

    public static String streamToString(InputStream inputStream) throws IOException {
        return new String(readStream(inputStream).array(), "UTF-8");
    }

    public void addPostParam(String str, String str2) {
        this.postParams.add(new BasicNameValuePair(str, str2));
    }

    public void addPostParams(Hashtable<String, String> hashtable) {
        if (hashtable == null) {
            return;
        }
        this.postParams.clear();
        for (Map.Entry<String, String> entry : hashtable.entrySet()) {
            this.postParams.add(new BasicNameValuePair(entry.getKey(), entry.getValue()));
        }
    }

    @Override
    protected ByteBuffer doInBackground(Uri... uriArr) {
        return execRequest(uriArr);
    }

    public String getLastRedirectURL() {
        return this.client.getLastRedirect();
    }

    public int getMaxRedirects() {
        return this.client.getMaxRedirects();
    }

    public PHHttpConn getPHHttpClient() {
        return this.client;
    }

    public String getPassword() {
        return this.password;
    }

    public ArrayList<NameValuePair> getPostParams() {
        return this.postParams;
    }

    public RequestType getRequestType() {
        return this.request_type;
    }

    public String getUsername() {
        return this.username;
    }

    public boolean isDownloading() {
        return this.isDownloading;
    }

    @Override
    protected void onCancelled() {
        this.isDownloading = false;
    }

    @Override
    protected void onPostExecute(ByteBuffer byteBuffer) {
        super.onPostExecute(byteBuffer);
        try {
            this.isDownloading = false;
            PHStringUtil.log("PHAsyncRequest elapsed time (ms) = " + (System.currentTimeMillis() - this.requestStart));
            if (this.lastError != null && this.delegate != null) {
                this.delegate.requestFailed(this.lastError);
            } else if (this.delegate != null) {
                this.delegate.requestFinished(byteBuffer, this.responseCode);
            }
        } catch (Exception e) {
            PHCrashReport.reportCrash(e, "PHAsyncRequest - onPostExecute", PHCrashReport.Urgency.critical);
        }
    }

    public void setMaxRedirects(int i) {
        this.client.setMaxRedirect(i);
    }

    public void setPHHttpClient(PHHttpConn pHHttpConn) {
        this.client = pHHttpConn;
    }

    public void setPassword(String str) {
        this.password = str;
        this.client.setPassword(str);
    }

    public void setUsername(String str) {
        this.username = str;
        this.client.setUsername(str);
    }
}
