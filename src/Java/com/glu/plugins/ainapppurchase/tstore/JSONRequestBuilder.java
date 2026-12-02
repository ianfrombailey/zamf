package com.glu.plugins.ainapppurchase.tstore;

import java.util.List;
import java.util.Locale;
import java.util.logging.Logger;
import org.json.JSONException;
import org.json.JSONStringer;

final class JSONRequestBuilder {
    private String action;
    private String appID;
    private final Logger log = Logger.getLogger(getClass().getName());
    private String method;
    private List<String> products;

    public JSONRequestBuilder() {
    }

    public String build() throws IllegalStateException {
        validate();
        try {
            JSONStringer stringer = new JSONStringer().object().key("method").value(this.method).key("param").object().key("appid").value(this.appID);
            if (this.action != null) {
                stringer.key("action").value(this.action);
            }
            if (this.products != null) {
                stringer.key("product_id").array();
                for (String product : this.products) {
                    stringer.value(product);
                }
                stringer.endArray();
            }
            stringer.endObject().endObject();
            return stringer.toString();
        } catch (JSONException ex) {
            String m = String.format(Locale.ENGLISH, "Failed to build JSON:\n%s", ex.toString());
            this.log.severe(m);
            return null;
        }
    }

    public String method() {
        return this.method;
    }

    public String appID() {
        return this.appID;
    }

    public String action() {
        return this.action;
    }

    public List<String> products() {
        return this.products;
    }

    public void setMethod(String method) {
        this.method = method;
    }

    public void setAppID(String appID) {
        this.appID = appID;
    }

    public void setAction(String action) {
        this.action = action;
    }

    public void setProducts(List<String> products) {
        this.products = products;
    }

    private void validate() throws IllegalStateException {
        if (this.method == null) {
            throw new IllegalStateException("method == null");
        }
        if (this.appID == null) {
            throw new IllegalStateException("appID == null");
        }
    }
}
