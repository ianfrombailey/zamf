package com.playhaven.src.publishersdk.metadata;

import android.content.Context;
import com.playhaven.src.common.PHAPIRequest;
import com.playhaven.src.publishersdk.content.PHContentView;
import java.util.Hashtable;

public class PHPublisherMetadataRequest extends PHAPIRequest {
    public String placement;

    public PHPublisherMetadataRequest(Context context, PHAPIRequest.Delegate delegate, String str) {
        this(context, str);
        setDelegate(delegate);
    }

    public PHPublisherMetadataRequest(Context context, String str) {
        super(context);
        this.placement = PHContentView.BROADCAST_EVENT;
        this.placement = str;
    }

    @Override
    public String baseURL() {
        return super.createAPIURL("/v3/publisher/content/");
    }

    @Override
    public Hashtable<String, String> getAdditionalParams() {
        Hashtable<String, String> hashtable = new Hashtable<>();
        if (this.placement != null) {
            hashtable.put("placement_id", this.placement);
        }
        hashtable.put("metadata", "1");
        return hashtable;
    }
}
