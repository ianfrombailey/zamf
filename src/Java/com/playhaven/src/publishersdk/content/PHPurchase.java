package com.playhaven.src.publishersdk.content;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.Parcel;
import android.os.Parcelable;

public class PHPurchase implements Parcelable {
    public static final Parcelable.Creator<PHPurchase> CREATOR = new Parcelable.Creator<PHPurchase>() {
        @Override
        public PHPurchase createFromParcel(Parcel parcel) {
            return new PHPurchase(parcel);
        }

        @Override
        public PHPurchase[] newArray(int i) {
            return new PHPurchase[i];
        }
    };
    public static final String NO_CONTENTVIEW_INTENT = "com.playhaven.null";
    public String callback;
    public String contentview_intent;
    public String name;
    public String product;
    public int quantity;
    public String receipt;
    public Resolution resolution;

    public enum Resolution {
        Buy("buy"),
        Cancel("cancel"),
        Error("error");

        private String type;

        Resolution(String str) {
            this.type = str;
        }

        public String getType() {
            return this.type;
        }
    }

    public PHPurchase() {
        this.contentview_intent = NO_CONTENTVIEW_INTENT;
    }

    public PHPurchase(Parcel parcel) {
        this.product = parcel.readString();
        if (this.product != null && this.product.equals("null")) {
            this.product = null;
        }
        this.name = parcel.readString();
        if (this.name != null && this.name.equals("null")) {
            this.name = null;
        }
        this.quantity = parcel.readInt();
        this.receipt = parcel.readString();
        if (this.receipt != null && this.receipt.equals("null")) {
            this.receipt = null;
        }
        this.callback = parcel.readString();
        if (this.callback != null && this.callback.equals("null")) {
            this.callback = null;
        }
        this.contentview_intent = parcel.readString();
        if (this.contentview_intent == null || !this.contentview_intent.equals("null")) {
            return;
        }
        this.contentview_intent = null;
    }

    public PHPurchase(String str) {
        this.contentview_intent = str;
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public void reportResolution(Resolution resolution, Activity activity) {
        this.resolution = resolution;
        Intent intent = new Intent(this.contentview_intent);
        Bundle bundle = new Bundle();
        bundle.putParcelable(PHContentView.Detail.Purchase.getKey(), this);
        intent.putExtra(PHContentView.BROADCAST_METADATA, bundle);
        activity.sendBroadcast(intent);
    }

    @Override
    public void writeToParcel(Parcel parcel, int i) {
        parcel.writeString(this.product == null ? "null" : this.product);
        parcel.writeString(this.name == null ? "null" : this.name);
        parcel.writeInt(this.quantity);
        parcel.writeString(this.receipt == null ? "null" : this.receipt);
        parcel.writeString(this.callback == null ? "null" : this.callback);
        parcel.writeString(this.contentview_intent == null ? "null" : this.contentview_intent);
    }
}
