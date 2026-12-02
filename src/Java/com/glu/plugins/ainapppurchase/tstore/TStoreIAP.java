package com.glu.plugins.ainapppurchase.tstore;

import android.app.Activity;
import android.content.DialogInterface;
import android.content.Intent;
import android.os.Bundle;
import android.os.Looper;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import com.glu.plugins.ainapppurchase.IAPType;
import com.glu.plugins.ainapppurchase.utils.MiscUtils;
import com.glu.plugins.ainapppurchase.utils.PropertiesHelper;
import com.glu.plugins.ajavatools.AJTUI;
import com.google.gson.Gson;
import com.google.gson.JsonSyntaxException;
import com.skplanet.dodo.IapPlugin;
import com.skplanet.dodo.IapResponse;
import java.io.File;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.logging.Level;
import java.util.logging.Logger;

public class TStoreIAP implements AInAppPurchase.IAP {
    private static final String TSTORE_SKU_MAPPING_KEY = "TSTORE_SKU_MAPPING";
    private String appKey;
    private int currentToken;
    private IapPlugin impl;
    private Looper looper;
    private PropertiesHelper props;
    private final Logger log = Logger.getLogger(getClass().getName());
    private Map<String, String> skuToIDMapping = new HashMap();
    private Map<String, String> idToSKUMapping = new HashMap();
    private final Map<String, ItemDescription> items = new HashMap();
    private final Map<String, String> ownedItems = new HashMap();

    @Override
    public void init(final Activity activity, String appKey, String dynamicPropertiesPath) {
        if (this.log.isLoggable(Level.FINEST)) {
            this.log.finest(String.format("context, appKey=\"%s\", dynprop=\"%s\"", appKey, dynamicPropertiesPath));
        }
        if (activity == null) {
            throw new IllegalArgumentException("context == null");
        }
        if (appKey == null) {
            throw new IllegalArgumentException("appKey == null");
        }
        this.appKey = appKey;
        File path = dynamicPropertiesPath != null ? new File(dynamicPropertiesPath) : null;
        this.props = new PropertiesHelper(activity, path);
        loadSKUMapping();
        new Thread("T Store looper") {
            @Override
            public void run() {
                Looper.prepare();
                TStoreIAP.this.looper = Looper.myLooper();
                try {
                    TStoreIAP.this.impl = IapPlugin.getPlugin(activity, "release");
                    AInAppPurchase.onBillingSupported(true);
                    AInAppPurchase.onSubscriptionSupported(false);
                    AInAppPurchase.onConnectionStatusChanged(AInAppPurchase.IAP.IAP_RESPONSE_SUCCESS, true, null);
                    Looper.loop();
                } catch (Exception ex) {
                    AInAppPurchase.onConnectionStatusChanged(AInAppPurchase.IAP.IAP_RESPONSE_ERROR, true, ex.getMessage());
                    TStoreIAP.this.destroy();
                }
            }
        }.start();
    }

    @Override
    public void destroy() {
        if (this.log.isLoggable(Level.FINEST)) {
            this.log.finest("destroy()");
        }
        if (this.impl != null) {
            this.impl.exit();
            this.impl = null;
        }
        if (this.looper != null) {
            this.looper.quit();
            this.looper = null;
        }
    }

    @Override
    public void queryStoreItems(String[] skus) {
        if (this.log.isLoggable(Level.FINEST)) {
            this.log.finest("queryStoreItems(<skus>)");
        }
        if (skus == null) {
            throw new IllegalArgumentException("skus == null");
        }
        List<String> skuList = Arrays.asList(skus);
        JSONRequestBuilder rb = new JSONRequestBuilder();
        rb.setMethod("request_product_info");
        rb.setAppID(this.appKey);
        List<String> products = convertSKUsToIDs(skuList);
        if (products.isEmpty()) {
            AInAppPurchase.onQueryStoreItemsResponseSuccessful(skuList);
            return;
        }
        rb.setProducts(products);
        String json = rb.build();
        Bundle res = this.impl.sendCommandRequest(json, new QueryStoreItemsCallback(skuList));
        RequestResult rr = new RequestResult(res);
        if (rr.code() != 0) {
            String m = String.format("queryStoreItems(): %s", rr.message());
            this.log.warning(m);
            AInAppPurchase.onQueryStoreItemsResponseFailed(rr.message());
        }
    }

    @Override
    public String getPrice(String sku) {
        ItemDescription desc = this.items.get(sku);
        if (desc != null) {
            return desc.price();
        }
        return null;
    }

    @Override
    public String getTitle(String sku) {
        ItemDescription desc = this.items.get(sku);
        if (desc != null) {
            return desc.title();
        }
        return null;
    }

    @Override
    public String getDescription(String sku) {
        ItemDescription desc = this.items.get(sku);
        if (desc != null) {
            return desc.description();
        }
        return null;
    }

    @Override
    public IAPType getType(String sku) {
        ItemDescription desc = this.items.get(sku);
        return desc != null ? desc.type() : IAPType.UNKNOWN;
    }

    @Override
    public void requestPurchase(final String sku, final IAPType type, String developerPayload) {
        if (this.log.isLoggable(Level.FINEST)) {
            this.log.finest(String.format("requestPurchase(sku=\"%s\", type=%s, payload=\"%s\")", sku, type, developerPayload));
        }
        if (type == IAPType.SUBSCRIPTION) {
            AInAppPurchase.onPurchaseFailed("Subscriptions are not supported", sku, type, 0);
            this.log.warning("Subscriptions are not supported");
            return;
        }
        if (hasItem(sku)) {
            String m = String.format("Item \"%s\" already owned, If it's unmanaged, it must be confirmed first", sku);
            this.log.warning(m);
            AInAppPurchase.onPurchaseFailed("Already owned", sku, type, 0);
            return;
        }
        String productID = this.skuToIDMapping.get(sku);
        if (productID == null) {
            String m2 = String.format("Unknown SKU \"%s\". Check %s property", sku, TSTORE_SKU_MAPPING_KEY);
            this.log.warning(m2);
            AInAppPurchase.onPurchaseFailed("Unknown SKU", sku, type, 0);
        } else {
            final String args = String.format(Locale.ENGLISH, "appid=%s&product_id=%s&api_version=%d", this.appKey, productID, 1);
            AJTUI.ShowAlert("tstore_popup", "", AJTUI.GetString("iap_confirmation_message", new String[]{getTitle(sku), getPrice(sku)}), AJTUI.GetString("notification_prompt_button_yes"), AJTUI.GetString("notification_prompt_button_no"), null, new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface dialog, int which) {
                    if (which == -1) {
                        Bundle res = TStoreIAP.this.impl.sendPaymentRequest(args, new RequestPurchaseCallback(sku, type, 0));
                        RequestResult rr = new RequestResult(res);
                        if (rr.code() != 0) {
                            String m3 = String.format("requestPurchase(): %s", rr.message());
                            TStoreIAP.this.log.warning(m3);
                            AInAppPurchase.onPurchaseFailed(rr.message(), sku, type, 0);
                            return;
                        }
                    } else {
                        AInAppPurchase.onPurchaseCancelled("Cancelled by user", sku, type, 0);
                    }
                    AJTUI.resetSingleAlert();
                }
            }, new DialogInterface.OnCancelListener() {
                @Override
                public void onCancel(DialogInterface dialog) {
                    AJTUI.resetSingleAlert();
                    AInAppPurchase.onPurchaseCancelled("Cancelled by user", sku, type, 0);
                }
            });
        }
    }

    @Override
    public void confirm(String token, String sku, IAPType type) {
        if (this.log.isLoggable(Level.FINEST)) {
            this.log.finest(String.format(Locale.ENGLISH, "confirm(token=\"%s\", sku=\"%s\", type=%s)", token, sku, type));
        }
        if (type != IAPType.INAPPPURCHASE_UNMANAGED) {
            if (this.log.isLoggable(Level.FINEST)) {
                this.log.finest("Not consumable - ignore");
                return;
            }
            return;
        }
        String productID = this.skuToIDMapping.get(sku);
        if (productID == null) {
            this.log.warning(String.format(Locale.ENGLISH, "Failed to map SKU \"%s\" to ID - ignore", sku));
            return;
        }
        List<String> products = new ArrayList<>();
        products.add(productID);
        JSONRequestBuilder rb = new JSONRequestBuilder();
        rb.setAppID(this.appKey);
        rb.setMethod("change_product_properties");
        rb.setAction("subtract_points");
        rb.setProducts(products);
        String json = rb.build();
        Bundle res = this.impl.sendCommandRequest(json, new ConsumeCallback(sku));
        RequestResult rr = new RequestResult(res);
        if (rr.code() != 0) {
            String m = String.format("confirm(): %s", rr.message());
            this.log.warning(m);
        }
    }

    @Override
    public void queryOwnedItems() {
        if (this.log.isLoggable(Level.FINEST)) {
            this.log.finest("queryOwnedItems()");
        }
        List<String> products = new ArrayList<>(this.idToSKUMapping.keySet());
        JSONRequestBuilder rb = new JSONRequestBuilder();
        rb.setAppID(this.appKey);
        rb.setMethod("request_purchase_history");
        rb.setProducts(products);
        Bundle res = this.impl.sendCommandRequest(rb.build(), new QueryOwnedItemsCallback());
        RequestResult rr = new RequestResult(res);
        if (rr.code() != 0) {
            String m = String.format("queryOwnedItems(): %s", rr.message());
            this.log.warning(m);
        }
    }

    @Override
    public void onActivityResult(int requestCode, int resultCode, Intent data) {
    }

    private void loadSKUMapping() {
        String p = this.props.getProperty(TSTORE_SKU_MAPPING_KEY);
        if (p == null) {
            String m = String.format("No SKU mapping configured. Check %s property", TSTORE_SKU_MAPPING_KEY);
            this.log.warning(m);
            return;
        }
        Map<String, String> mapping = new HashMap<>();
        String[] entries = p.split("\\|");
        for (String entry : entries) {
            String[] fields = entry.split(";");
            if (fields.length != 2) {
                String m2 = String.format("Invalid entry \"%s\" in property %s", entry, TSTORE_SKU_MAPPING_KEY);
                this.log.warning(m2);
            } else {
                mapping.put(fields[0].trim().toLowerCase(Locale.ENGLISH), fields[1].trim().toLowerCase(Locale.ENGLISH));
            }
        }
        setSKUMapping(mapping);
    }

    private void setSKUMapping(Map<String, String> skuMapping) {
        if (skuMapping == null) {
            throw new IllegalArgumentException("skuMapping == null");
        }
        Map<String, String> newIdToSKUMapping = new HashMap<>();
        for (Map.Entry<String, String> p : skuMapping.entrySet()) {
            newIdToSKUMapping.put(p.getValue(), p.getKey());
        }
        this.skuToIDMapping = skuMapping;
        this.idToSKUMapping = newIdToSKUMapping;
    }

    private List<String> convertSKUsToIDs(List<String> skus) {
        List<String> ret = new ArrayList<>();
        for (String sku : skus) {
            String productID = this.skuToIDMapping.get(sku);
            if (productID == null) {
                this.log.warning(String.format(Locale.ENGLISH, "Unknown SKU \"%s\" - ignore", sku));
            } else {
                ret.add(productID);
            }
        }
        return ret;
    }

    private synchronized boolean hasItem(String sku) {
        return this.ownedItems.containsKey(sku);
    }

    private synchronized void consumeItem(String sku) {
        this.ownedItems.remove(sku);
    }

    private synchronized String generateToken(String sku) {
        String ret;
        ret = this.ownedItems.get(sku);
        if (ret == null) {
            ret = String.format(Locale.ENGLISH, "FAKE_%d", Integer.valueOf(this.currentToken));
            this.currentToken++;
            this.ownedItems.put(sku, ret);
        }
        return ret;
    }

    private synchronized String setToken(String sku, String token) {
        this.ownedItems.put(sku, token);
        return token;
    }

    private class QueryOwnedItemsCallback implements IapPlugin.RequestCallback {
        private final Logger log = Logger.getLogger(getClass().getName());

        public QueryOwnedItemsCallback() {
        }

        @Override
        public void onError(String requestId, String errCode, String errMsg) {
            this.log.warning(String.format(Locale.ENGLISH, "onError(id=\"%s\", code=\"%s\", msg=\"%s\"", requestId, errCode, errMsg));
        }

        @Override
        public void onResponse(IapResponse response) {
            String content = response.getContentToString();
            if (this.log.isLoggable(Level.FINEST)) {
                this.log.finest(String.format(Locale.ENGLISH, "onResponse(response=\"%s\")", content));
            }
            if (content == null) {
                this.log.warning("Invalid content - ignore");
                return;
            }
            try {
                Gson gson = new Gson();
                JSONResponse r = (JSONResponse) gson.fromJson(content, JSONResponse.class);
                try {
                    r.validate();
                    if (r.result().code() != 0) {
                        String m = String.format(Locale.ENGLISH, "Failed request: \"%s\"", r.result().message());
                        this.log.warning(m);
                    } else {
                        onResponseImpl(r);
                    }
                } catch (JSONResponse.InvalidDataException ex) {
                    String m2 = String.format("Invalid server response:\nreason=\"%s\"\n%s", ex.getMessage(), content);
                    this.log.warning(m2);
                }
            } catch (JsonSyntaxException ex2) {
                this.log.warning("Failed to parse JSON");
                this.log.throwing(getClass().getName(), "onResponse", ex2);
            }
        }

        private void onResponseImpl(JSONResponse response) {
            JSONResponse.Product[] products = response.result().products();
            int count = products.length;
            List<String> skus = new ArrayList<>(count);
            List<IAPType> types = new ArrayList<>(count);
            List<JSONResponse.Product> filteredProducts = new ArrayList<>(count);
            for (JSONResponse.Product product : products) {
                String sku = (String) TStoreIAP.this.idToSKUMapping.get(product.id());
                if (sku == null) {
                    String m = String.format("Unknown product ID: \"%s\" - ignore", product.id());
                    this.log.warning(m);
                } else {
                    filteredProducts.add(product);
                    skus.add(sku);
                    String kind = product.kind();
                    IAPType type = IAPType.UNKNOWN;
                    if (kind.equals("consumable") || kind.equals("non-consumable")) {
                        type = IAPType.INAPPPURCHASE;
                    }
                    types.add(type);
                }
            }
            List<IAPType> types2 = MiscUtils.adjustTypes(TStoreIAP.this.props, skus, types);
            int filteredCount = filteredProducts.size();
            for (int i = 0; i < filteredCount; i++) {
                if (filteredProducts.get(i).status().code().equals("PH00")) {
                    String sku2 = skus.get(i);
                    String token = TStoreIAP.this.generateToken(sku2);
                    AInAppPurchase.onReceiptPending(token, sku2, null, null, null, types2.get(i), 1);
                }
            }
        }
    }

    private class QueryStoreItemsCallback implements IapPlugin.RequestCallback {
        private final Logger log = Logger.getLogger(getClass().getName());
        private final List<String> skus;

        public QueryStoreItemsCallback(List<String> skus) {
            this.skus = skus;
        }

        @Override
        public void onError(String requestId, String errCode, String errMsg) {
            this.log.warning(String.format(Locale.ENGLISH, "onError(id=\"%s\", code=\"%s\", msg=\"%s\"", requestId, errCode, errMsg));
            AInAppPurchase.onQueryStoreItemsResponseFailed(errMsg);
        }

        @Override
        public void onResponse(IapResponse response) {
            String content = response.getContentToString();
            if (this.log.isLoggable(Level.FINEST)) {
                this.log.finest(String.format("onResponse(response=\"%s\")", content));
            }
            if (content == null) {
                this.log.warning("Invalid content - ignore");
                AInAppPurchase.onQueryStoreItemsResponseFailed("No content");
                return;
            }
            try {
                Gson gson = new Gson();
                JSONResponse r = (JSONResponse) gson.fromJson(content, JSONResponse.class);
                r.validate();
                if (r.result().code() != 0) {
                    String m = r.result().message();
                    this.log.warning(m);
                    AInAppPurchase.onQueryStoreItemsResponseFailed(String.format(Locale.ENGLISH, "Failed request: \"%s\"", m));
                    return;
                }
                JSONResponse.Product[] arr$ = r.result().products();
                for (JSONResponse.Product product : arr$) {
                    String id = product.id();
                    String sku = (String) TStoreIAP.this.idToSKUMapping.get(id);
                    if (sku == null) {
                        this.log.warning(String.format(Locale.ENGLISH, "Unknown item: \"%s\"", id));
                    } else {
                        String title = product.name();
                        String kind = product.kind();
                        String price = String.format(Locale.ENGLISH, "₩%s", product.price());
                        IAPType iapType = IAPType.UNKNOWN;
                        if (kind.equals("consumable")) {
                            iapType = IAPType.INAPPPURCHASE_UNMANAGED;
                        } else if (kind.equals("non-consumable")) {
                            iapType = IAPType.INAPPPURCHASE_MANAGED;
                        }
                        ItemDescription desc = new ItemDescription(sku, title, null, iapType, price);
                        TStoreIAP.this.items.put(sku, desc);
                    }
                }
                AInAppPurchase.onQueryStoreItemsResponseSuccessful(this.skus);
            } catch (JSONResponse.InvalidDataException ex) {
                this.log.warning(String.format("Invalid server response:\nreason=\"%s\"\n%s", ex.getMessage(), content));
                AInAppPurchase.onQueryStoreItemsResponseFailed("Invalid server response");
            } catch (JsonSyntaxException ex2) {
                this.log.warning("Failed to parse JSON");
                this.log.throwing(getClass().getName(), "onResponse", ex2);
                AInAppPurchase.onQueryStoreItemsResponseFailed("Failed to parse JSON");
            }
        }
    }

    private class RequestPurchaseCallback implements IapPlugin.RequestCallback {
        private final int flags;
        private final Logger log = Logger.getLogger(getClass().getName());
        private final String sku;
        private final IAPType type;

        public RequestPurchaseCallback(String sku, IAPType type, int flags) {
            List<String> skus = new ArrayList<>();
            skus.add(sku);
            List<IAPType> types = new ArrayList<>();
            types.add(type);
            List<IAPType> types2 = MiscUtils.adjustTypes(TStoreIAP.this.props, skus, types);
            this.sku = sku;
            this.type = types2.get(0);
            this.flags = flags;
        }

        @Override
        public void onError(String requestId, String errCode, String errMsg) {
            this.log.warning(String.format(Locale.ENGLISH, "onError(id=\"%s\", code=\"%s\", msg=\"%s\"", requestId, errCode, errMsg));
            AInAppPurchase.onPurchaseFailed(errMsg, this.sku, this.type, this.flags);
        }

        @Override
        public void onResponse(IapResponse response) {
            String content = response.getContentToString();
            if (this.log.isLoggable(Level.FINEST)) {
                this.log.finest(String.format("onResponse(response=\"%s\")", content));
            }
            if (content == null) {
                this.log.warning("Invalid content - ignore");
                AInAppPurchase.onPurchaseFailed("No content", this.sku, this.type, this.flags);
            }
            try {
                Gson gson = new Gson();
                JSONResponse r = (JSONResponse) gson.fromJson(content, JSONResponse.class);
                try {
                    r.validate();
                    switch (r.result().code()) {
                        case 0:
                            String data = r.result().receipt();
                            String token = TStoreIAP.this.setToken(this.sku, r.result().txID());
                            AInAppPurchase.onReceiptPending(token, this.sku, null, data, null, this.type, this.flags);
                            break;
                        case 9100:
                            AInAppPurchase.onPurchaseCancelled("Cancelled by user", this.sku, this.type, this.flags);
                            break;
                        default:
                            String m = String.format(Locale.ENGLISH, "Failed request: \"%s\"", r.result().message());
                            AInAppPurchase.onPurchaseFailed(m, this.sku, this.type, this.flags);
                            break;
                    }
                } catch (JSONResponse.InvalidDataException ex) {
                    String m2 = String.format("Invalid server response:\nreason=\"%s\"\n%s", ex.getMessage(), content);
                    this.log.warning(m2);
                    AInAppPurchase.onPurchaseFailed("Invalid server response", this.sku, this.type, this.flags);
                }
            } catch (JsonSyntaxException ex2) {
                this.log.warning("Failed to parse JSON");
                this.log.throwing(getClass().getName(), "onResponse", ex2);
                AInAppPurchase.onPurchaseFailed("Failed to parse JSON", this.sku, this.type, this.flags);
            }
        }
    }

    private class ConsumeCallback implements IapPlugin.RequestCallback {
        private final Logger log = Logger.getLogger(getClass().getName());
        private final String sku;

        public ConsumeCallback(String sku) {
            this.sku = sku;
        }

        @Override
        public void onError(String requestId, String errCode, String errMsg) {
            this.log.warning(String.format(Locale.ENGLISH, "onError(id=\"%s\", code=\"%s\", msg=\"%s\"", requestId, errCode, errMsg));
        }

        @Override
        public void onResponse(IapResponse response) {
            String content = response.getContentToString();
            if (this.log.isLoggable(Level.FINEST)) {
                this.log.finest(String.format("onResponse(response=\"%s\")", content));
            }
            if (content == null) {
                this.log.warning("Invalid content - ignore");
                return;
            }
            try {
                Gson gson = new Gson();
                JSONResponse r = (JSONResponse) gson.fromJson(content, JSONResponse.class);
                try {
                    r.validate();
                    if (r.result().code() != 0) {
                        String m = String.format(Locale.ENGLISH, "Failed request: \"%s\"", r.result().message());
                        this.log.warning(m);
                    } else {
                        onResponseImpl(r);
                    }
                } catch (JSONResponse.InvalidDataException ex) {
                    String m2 = String.format("Invalid server response:\nreason=\"%s\"\n%s", ex.getMessage(), content);
                    this.log.warning(m2);
                }
            } catch (JsonSyntaxException ex2) {
                this.log.warning("Failed to parse JSON");
                this.log.throwing(getClass().getName(), "onResponse", ex2);
            }
        }

        private void onResponseImpl(JSONResponse response) {
            TStoreIAP.this.consumeItem(this.sku);
        }
    }
}
