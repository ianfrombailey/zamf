package com.playhaven.src.publishersdk.content;

import android.graphics.RectF;
import android.net.Uri;
import android.os.Bundle;
import android.os.Parcel;
import android.os.Parcelable;
import com.playhaven.src.utils.PHStringUtil;
import java.util.HashMap;
import java.util.Iterator;
import org.json.JSONException;
import org.json.JSONObject;

public class PHContent implements Parcelable {
    public static final Parcelable.Creator<PHContent> CREATOR = new Parcelable.Creator<PHContent>() {
        @Override
        public PHContent createFromParcel(Parcel parcel) {
            return new PHContent(parcel);
        }

        @Override
        public PHContent[] newArray(int i) {
            return new PHContent[i];
        }
    };
    public static final String PARCEL_NULL = "null";
    public double closeButtonDelay;
    public String closeURL;
    public JSONObject context;
    private HashMap<String, JSONObject> frameDict;
    public boolean preloaded;
    public TransitionType transition;
    public Uri url;

    public enum TransitionType {
        Unknown,
        Modal,
        Dialog
    }

    public PHContent() {
        this.transition = TransitionType.Modal;
        this.preloaded = false;
        this.frameDict = new HashMap<>();
        this.closeButtonDelay = 10.0d;
        this.transition = TransitionType.Modal;
    }

    public PHContent(Parcel parcel) {
        this.transition = TransitionType.Modal;
        this.preloaded = false;
        this.frameDict = new HashMap<>();
        String string = parcel.readString();
        if (string != null && !string.equals("null")) {
            this.transition = TransitionType.valueOf(string);
        }
        this.closeURL = parcel.readString();
        if (this.closeURL != null && this.closeURL.equals("null")) {
            this.closeURL = null;
        }
        try {
            String string2 = parcel.readString();
            if (string2 != null && !string2.equals("null")) {
                this.context = new JSONObject(string2);
            }
        } catch (JSONException e) {
            PHStringUtil.log("Error hydrating PHContent JSON context from Parcel: " + e.getLocalizedMessage());
        }
        String string3 = parcel.readString();
        if (string3 != null && !string3.equals("null")) {
            this.url = Uri.parse(string3);
        }
        this.closeButtonDelay = parcel.readDouble();
        this.preloaded = parcel.readByte() == 1;
        Bundle bundle = parcel.readBundle();
        if (bundle != null) {
            for (String str : bundle.keySet()) {
                try {
                    this.frameDict.put(str, new JSONObject(bundle.getString(str)));
                } catch (JSONException e2) {
                    PHStringUtil.log("Error deserializing frameDict from bundle in PHContent");
                }
            }
        }
    }

    public PHContent(JSONObject jSONObject) {
        this.transition = TransitionType.Modal;
        this.preloaded = false;
        this.frameDict = new HashMap<>();
        fromJSON(jSONObject);
    }

    private void setFrameDict(JSONObject jSONObject) {
        this.frameDict.clear();
        try {
            Iterator<String> itKeys = jSONObject.keys();
            while (itKeys.hasNext()) {
                String next = itKeys.next();
                this.frameDict.put(next, (JSONObject) jSONObject.get(next));
            }
        } catch (JSONException e) {
            e.printStackTrace();
        }
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public void fromJSON(JSONObject jSONObject) {
        try {
            Object objOpt = jSONObject.opt("frame");
            String strOptString = jSONObject.optString("url");
            String strOptString2 = jSONObject.optString("transition");
            this.closeButtonDelay = jSONObject.optDouble("close_delay");
            this.closeURL = jSONObject.optString("close_ping");
            this.frameDict.clear();
            if (objOpt instanceof String) {
                this.frameDict.put((String) objOpt, new JSONObject(String.format("{\"%s\" : \"%s\"}", objOpt, objOpt)));
            } else if (objOpt instanceof JSONObject) {
                setFrameDict((JSONObject) objOpt);
            }
            this.url = strOptString.compareTo(PHContentView.BROADCAST_EVENT) != 0 ? Uri.parse(strOptString) : null;
            JSONObject jSONObjectOptJSONObject = jSONObject.optJSONObject("context");
            if (!JSONObject.NULL.equals(jSONObjectOptJSONObject) && jSONObjectOptJSONObject.length() > 0) {
                this.context = jSONObjectOptJSONObject;
            }
            if (strOptString2.compareTo(PHContentView.BROADCAST_EVENT) != 0) {
                if (strOptString2.equals("PH_MODAL")) {
                    this.transition = TransitionType.Modal;
                } else if (strOptString2.equals("PH_DIALOG")) {
                    this.transition = TransitionType.Dialog;
                } else {
                    this.transition = null;
                }
            }
        } catch (JSONException e) {
            e.printStackTrace();
        }
    }

    public RectF getFrame(int i) {
        JSONObject jSONObject;
        String str = i == 2 ? "PH_LANDSCAPE" : "PH_PORTRAIT";
        if (this.frameDict.containsKey("PH_FULLSCREEN")) {
            return new RectF(0.0f, 0.0f, 2.1474836E9f, 2.1474836E9f);
        }
        if (!this.frameDict.containsKey(str) || (jSONObject = this.frameDict.get(str)) == null) {
            return new RectF(0.0f, 0.0f, 0.0f, 0.0f);
        }
        float fOptDouble = (float) jSONObject.optDouble("x");
        float fOptDouble2 = (float) jSONObject.optDouble("y");
        return new RectF(fOptDouble, fOptDouble2, ((float) jSONObject.optDouble("w")) + fOptDouble, ((float) jSONObject.optDouble("h")) + fOptDouble2);
    }

    public String toString() {
        String string;
        try {
            string = this.context.toString(2);
        } catch (JSONException e) {
            e.printStackTrace();
            string = "(NULL)";
        }
        return String.format("Close URL: %s - Close Delay: %.1f - URL: %s\n\n---------------------------------\nJSON Context: %s", this.closeURL, Double.valueOf(this.closeButtonDelay), this.url, string);
    }

    @Override
    public void writeToParcel(Parcel parcel, int i) {
        parcel.writeString(this.transition != null ? this.transition.name() : "null");
        parcel.writeString(this.closeURL != null ? this.closeURL : "null");
        parcel.writeString(this.context != null ? this.context.toString() : "null");
        parcel.writeString(this.url != null ? this.url.toString() : "null");
        parcel.writeDouble(this.closeButtonDelay);
        parcel.writeByte((byte) (this.preloaded ? 1 : 0));
        if (this.frameDict != null) {
            Bundle bundle = new Bundle();
            for (String str : this.frameDict.keySet()) {
                bundle.putString(str, this.frameDict.get(str).toString());
            }
            parcel.writeBundle(bundle);
        }
    }
}
