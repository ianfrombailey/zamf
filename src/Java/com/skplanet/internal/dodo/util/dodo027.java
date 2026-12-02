package com.skplanet.internal.dodo.util;

import android.os.Parcel;
import android.os.Parcelable;
import com.skplanet.dodo.IapPlugin;
import java.util.concurrent.atomic.AtomicLong;

public class dodo027 implements Parcelable {
    static final AtomicLong BASE_UNIQUE = new AtomicLong(System.currentTimeMillis());
    public static final Parcelable.Creator<dodo027> CREATOR = new Parcelable.Creator<dodo027>() {

        @Override
        public dodo027 createFromParcel(Parcel in) {
            return new dodo027(in);
        }

        @Override
        public dodo027[] newArray(int size) {
            return new dodo027[size];
        }
    };
    private IapPlugin.RequestCallback _c;
    private String _p;
    private final int _t;
    private String _u;

    public interface Type {
        public static final int COMMAND = 65281;
        public static final int PAYMENT = 65282;
    }

    public static dodo027 dodo021(String reqParam, IapPlugin.RequestCallback cb) {
        return new dodo027(65282, reqParam, cb, dodo026());
    }

    public static dodo027 dodo022(String json, IapPlugin.RequestCallback cb) {
        return new dodo027(65281, json, cb, dodo026());
    }

    public final String dodo023() {
        return this._u;
    }

    public final IapPlugin.RequestCallback dodo024() {
        return this._c;
    }

    public final String dodo025() {
        return this._p;
    }

    public dodo027(int requestType) {
        this._t = requestType;
    }

    public dodo027(int requestType, String reqParam, IapPlugin.RequestCallback cb, String uid) {
        this._t = requestType;
        this._p = reqParam;
        this._c = cb;
        this._u = uid;
    }

    public dodo027(Parcel in) {
        this._u = in.readString();
        this._t = in.readInt();
        this._p = in.readString();
    }

    public static String dodo026() {
        return String.valueOf(BASE_UNIQUE.getAndIncrement());
    }

    @Override
    public int describeContents() {
        return 0;
    }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeString(this._u);
        dest.writeInt(this._t);
        dest.writeString(this._p);
    }
}
