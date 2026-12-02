package com.facebook.android;

import android.util.Log;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.net.MalformedURLException;
import org.json.JSONException;
import org.json.JSONObject;

public abstract class AsyncRequestListener implements AsyncFacebookRunner.RequestListener {
    public abstract void onComplete(JSONObject jSONObject);

    public abstract void wrapUp(boolean z);

    @Override
    public void onComplete(String response) {
        try {
            JSONObject obj = Util.parseJson(response);
            onComplete(obj);
        } catch (FacebookError e) {
            Log.i("facebook-stream", "Facebook Error:" + e.getMessage());
            wrapUp(false);
        } catch (JSONException e2) {
            e2.printStackTrace();
            Log.i("facebook-stream", "JSON Error:" + e2.getMessage());
            wrapUp(false);
        }
    }

    @Override
    public void onFacebookError(FacebookError e) {
        Log.i("stream", "Facebook Error:" + e.getMessage());
        wrapUp(false);
    }

    @Override
    public void onFileNotFoundException(FileNotFoundException e) {
        Log.i("stream", "Resource not found:" + e.getMessage());
        wrapUp(false);
    }

    @Override
    public void onIOException(IOException e) {
        Log.i("stream", "Network Error:" + e.getMessage());
        wrapUp(false);
    }

    @Override
    public void onMalformedURLException(MalformedURLException e) {
        Log.i("stream", "Invalid URL:" + e.getMessage());
        wrapUp(false);
    }
}
