package com.glu.plugins.ainapppurchase.tstore;

import com.glu.plugins.ainapppurchase.IAPType;

class ItemDescription {
    private final String description;
    private final String price;
    private final String sku;
    private final String title;
    private final IAPType type;

    public ItemDescription(String sku, String title, String description, IAPType type, String price) {
        this.sku = sku;
        this.title = title;
        this.description = description;
        this.type = type;
        this.price = price;
    }

    public String sku() {
        return this.sku;
    }

    public String title() {
        return this.title;
    }

    public String description() {
        return this.description;
    }

    public IAPType type() {
        return this.type;
    }

    public String price() {
        return this.price;
    }
}
