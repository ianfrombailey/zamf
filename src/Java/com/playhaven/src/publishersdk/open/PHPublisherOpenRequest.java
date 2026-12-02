package com.playhaven.src.publishersdk.open;

import android.content.Context;
import com.jakewharton.DiskLruCache;
import com.playhaven.src.common.PHAPIRequest;
import com.playhaven.src.common.PHConfig;
import com.playhaven.src.common.PHCrashReport;
import com.playhaven.src.common.PHSession;
import java.io.File;
import java.io.IOException;
import java.util.Hashtable;
import java.util.concurrent.ConcurrentLinkedQueue;
import org.json.JSONArray;
import org.json.JSONObject;

public class PHPublisherOpenRequest extends PHAPIRequest implements PHPrefetchTask.Listener {
    private ConcurrentLinkedQueue<PHPrefetchTask> prefetchTasks;
    private PrefetchListener prefetch_listener;
    private PHSession session;
    public boolean startPrecachingImmediately;

    public interface PrefetchListener {
        void prefetchFinished(PHPublisherOpenRequest pHPublisherOpenRequest);
    }

    public PHPublisherOpenRequest(Context context) {
        super(context);
        this.prefetchTasks = new ConcurrentLinkedQueue<>();
        this.startPrecachingImmediately = true;
        synchronized (PHPublisherOpenRequest.class) {
            try {
                if (PHConfig.precache) {
                    DiskLruCache sharedDiskCache = DiskLruCache.getSharedDiskCache();
                    if (sharedDiskCache == null) {
                        DiskLruCache.createSharedDiskCache(new File(context.getCacheDir() + File.separator + PHAPIRequest.API_CACHE_SUBDIR), APP_CACHE_VERSION.intValue(), 1, PHConfig.precache_size);
                    } else if (sharedDiskCache.isClosed()) {
                        sharedDiskCache.open();
                    }
                }
            } catch (Exception e) {
                PHCrashReport.reportCrash(e, "PHPublisherOpenRequest - PHPublisherOpenRequest", PHCrashReport.Urgency.critical);
            }
        }
        this.session = PHSession.getInstance(context);
    }

    public PHPublisherOpenRequest(Context context, PHAPIRequest.Delegate delegate) {
        this(context);
        setDelegate(delegate);
    }

    @Override
    public String baseURL() {
        return super.createAPIURL("/v3/publisher/open/");
    }

    @Override
    public Hashtable<String, String> getAdditionalParams() {
        Hashtable<String, String> hashtable = new Hashtable<>();
        hashtable.put("ssum", String.valueOf(this.session.getTotalTime()));
        hashtable.put("scount", String.valueOf(this.session.getSessionCount()));
        return hashtable;
    }

    public PrefetchListener getPrefetchListener() {
        return this.prefetch_listener;
    }

    public ConcurrentLinkedQueue<PHPrefetchTask> getPrefetchTasks() {
        return this.prefetchTasks;
    }

    public PHSession getSession() {
        return this.session;
    }

    @Override
    public void handleRequestSuccess(JSONObject jSONObject) {
        if (PHConfig.precache && jSONObject.has("precache")) {
            this.prefetchTasks.clear();
            JSONArray jSONArrayOptJSONArray = jSONObject.optJSONArray("precache");
            if (jSONArrayOptJSONArray != null) {
                for (int i = 0; i < jSONArrayOptJSONArray.length(); i++) {
                    String strOptString = jSONArrayOptJSONArray.optString(i);
                    if (strOptString != null) {
                        PHPrefetchTask pHPrefetchTask = new PHPrefetchTask();
                        pHPrefetchTask.setOnPrefetchDoneListener(this);
                        pHPrefetchTask.setURL(strOptString);
                        this.prefetchTasks.add(pHPrefetchTask);
                    }
                }
            }
            if (this.startPrecachingImmediately) {
                startNextPrefetch();
            }
        }
        if (this.prefetchTasks.size() == 0) {
            try {
                DiskLruCache.getSharedDiskCache().close();
            } catch (IOException e) {
                PHCrashReport.reportCrash(e, "PHPublisherOpenRequest - handleRequestSuccess", PHCrashReport.Urgency.high);
            }
        }
        this.session.startAndReset();
        super.handleRequestSuccess(jSONObject);
    }

    @Override
    public void prefetchDone(int i) {
        try {
            if (this.prefetchTasks.size() <= 0 || !this.startPrecachingImmediately) {
                DiskLruCache.getSharedDiskCache().close();
                if (this.prefetch_listener != null) {
                    this.prefetch_listener.prefetchFinished(this);
                }
            } else {
                startNextPrefetch();
            }
        } catch (Exception e) {
            PHCrashReport.reportCrash(e, "PHPublisherOpenRequest - prefetchDone", PHCrashReport.Urgency.low);
        }
    }

    @Override
    public void send() {
        this.session.start();
        super.send();
    }

    public void setPrefetchListener(PrefetchListener prefetchListener) {
        this.prefetch_listener = prefetchListener;
    }

    public void startNextPrefetch() {
        if (this.prefetchTasks.size() > 0) {
            this.prefetchTasks.poll().execute(new Integer[0]);
        }
    }
}
