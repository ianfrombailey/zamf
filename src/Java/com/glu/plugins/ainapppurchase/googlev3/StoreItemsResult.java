package com.glu.plugins.ainapppurchase.googlev3;

import java.util.Hashtable;
import java.util.List;
import org.json.JSONObject;

public class StoreItemsResult {
    private final Exception exception;
    private final Hashtable<String, JSONObject> items;
    private final List<String> requestedSkus;

    public StoreItemsResult(Hashtable<String, JSONObject> items, List<String> requestedSkus) {
        this.exception = null;
        this.items = items;
        this.requestedSkus = requestedSkus;
    }

    public StoreItemsResult(Exception exception) {
        this.exception = exception;
        this.items = null;
        this.requestedSkus = null;
    }

    public Exception getException() {
        return this.exception;
    }

    public List<String> getRequestedSkus() {
        return this.requestedSkus;
    }

    public Hashtable<String, JSONObject> getItems() {
        return this.items;
    }
}
