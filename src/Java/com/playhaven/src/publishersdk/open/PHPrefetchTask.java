package com.playhaven.src.publishersdk.open;

import android.os.AsyncTask;
import android.os.Build;
import com.jakewharton.DiskLruCache;
import com.playhaven.src.common.PHAPIRequest;
import com.playhaven.src.common.PHCrashReport;
import com.playhaven.src.utils.PHStringUtil;
import java.io.BufferedOutputStream;
import java.net.MalformedURLException;
import java.net.URL;
import java.util.zip.GZIPInputStream;
import org.apache.http.Header;
import org.apache.http.HttpEntity;
import org.apache.http.HttpResponse;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.impl.client.DefaultHttpClient;

public class PHPrefetchTask extends AsyncTask<Integer, Integer, Integer> {
    private static final Integer BUFFER_SIZE = 1024;
    private DiskLruCache cache;
    public Listener listener;
    public URL url;

    public interface Listener {
        void prefetchDone(int i);
    }

    private void disableConnectionReuseIfNecessary() {
        if (Build.VERSION.SDK_INT < 8) {
            System.setProperty("http.keepAlive", "false");
        }
    }

    // downloads the url into the precache, ungzipping it when the server sent gzip. the http status comes back.
    @Override
    protected Integer doInBackground(Integer... numArr) {
        int statusCode = 400;
        disableConnectionReuseIfNecessary();
        try {
            synchronized (this) {
                if (this.url == null) {
                    return Integer.valueOf(400);
                }
                DefaultHttpClient defaultHttpClient = new DefaultHttpClient();
                HttpGet httpGet = new HttpGet(this.url.toString());
                httpGet.addHeader("Accept-Encoding", "gzip");
                HttpResponse httpResponseExecute = defaultHttpClient.execute(httpGet);
                statusCode = httpResponseExecute.getStatusLine().getStatusCode();
                if (statusCode != 200) {
                    return Integer.valueOf(statusCode);
                }
                HttpEntity entity = httpResponseExecute.getEntity();
                DiskLruCache.Editor editorEdit = getCache().edit(this.url.toString());
                BufferedOutputStream bufferedOutputStream = new BufferedOutputStream(editorEdit.newOutputStream(PHAPIRequest.PRECACHE_FILE_KEY_INDEX.intValue()));
                Header contentEncoding = entity.getContentEncoding();
                String value = contentEncoding == null ? null : contentEncoding.getValue();
                if (value == null || !value.equalsIgnoreCase("gzip")) {
                    entity.writeTo(bufferedOutputStream);
                } else {
                    GZIPInputStream gZIPInputStream = new GZIPInputStream(entity.getContent());
                    byte[] bArr = new byte[BUFFER_SIZE.intValue()];
                    while (true) {
                        int i2 = gZIPInputStream.read(bArr);
                        if (i2 == -1) {
                            break;
                        }
                        bufferedOutputStream.write(bArr, 0, i2);
                    }
                    gZIPInputStream.close();
                }
                bufferedOutputStream.flush();
                bufferedOutputStream.close();
                editorEdit.commit();
                defaultHttpClient.getConnectionManager().shutdown();
                getCache().flush();
            }
        } catch (Exception e) {
            PHCrashReport.reportCrash(e, "PHPrefetchTask - doInBackground", PHCrashReport.Urgency.low);
        }
        return Integer.valueOf(statusCode);
    }

    public DiskLruCache getCache() {
        if (this.cache == null) {
            this.cache = DiskLruCache.getSharedDiskCache();
        }
        return this.cache;
    }

    public Listener getOnPrefetchDoneListener() {
        return this.listener;
    }

    public URL getURL() {
        return this.url;
    }

    @Override
    protected void onPostExecute(Integer num) {
        PHStringUtil.log("Pre-fetch finished with response code: " + num);
        if (this.listener != null) {
            this.listener.prefetchDone(num.intValue());
        }
    }

    @Override
    protected void onProgressUpdate(Integer... numArr) {
        PHStringUtil.log("Progress update in prefetch operation: " + numArr);
    }

    public void setCache(DiskLruCache diskLruCache) {
        this.cache = diskLruCache;
    }

    public void setOnPrefetchDoneListener(Listener listener) {
        this.listener = listener;
    }

    public void setURL(String str) {
        try {
            this.url = new URL(str);
        } catch (MalformedURLException e) {
            this.url = null;
            PHStringUtil.log("Malformed URL in PHPrefetchTask: " + str);
        }
    }
}
