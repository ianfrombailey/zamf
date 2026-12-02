package com.skplanet.internal.dodo.util;

import android.text.TextUtils;
import org.json.JSONException;
import org.json.JSONObject;

public class dodo042 {
    public static boolean dodo039(String in) {
        JSONObject o;
        if (TextUtils.isEmpty(in) || (o = dodo040(in)) == null) {
            return false;
        }
        return dodo041(o);
    }

    private static JSONObject dodo040(String in) {
        try {
            JSONObject o = new JSONObject(in);
            return o;
        } catch (JSONException e) {
            return null;
        } catch (Throwable th) {
            return null;
        }
    }

    private static boolean dodo041(JSONObject o) {
        return o != null && o.has("method") && o.has("param");
    }
}
