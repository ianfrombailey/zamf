package com.playhaven.src.publishersdk.content;

import android.os.Parcel;
import android.os.Parcelable;

public class PHReward implements Parcelable {
    public static final Parcelable.Creator<PHReward> CREATOR = new Parcelable.Creator<PHReward>() {
        @Override
        public PHReward createFromParcel(Parcel parcel) {
            return new PHReward(parcel);
        }

        @Override
        public PHReward[] newArray(int i) {
            return new PHReward[i];
        }
    };
    public String name;
    public int quantity;
    public String receipt;

    public PHReward() {
    }

    public PHReward(Parcel parcel) {
        this.name = parcel.readString();
        if (this.name != null && this.name.equals("null")) {
            this.name = null;
        }
        this.quantity = parcel.readInt();
        this.receipt = parcel.readString();
        if (this.receipt == null || !this.receipt.equals("null")) {
            return;
        }
        this.receipt = null;
    }

    @Override
    public int describeContents() {
        return 0;
    }

    @Override
    public void writeToParcel(Parcel parcel, int i) {
        parcel.writeString(this.name == null ? "null" : this.name);
        parcel.writeInt(this.quantity);
        parcel.writeString(this.receipt == null ? "null" : this.receipt);
    }
}
