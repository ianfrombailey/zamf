package com.amazon.ags.jni.profiles;

import android.util.Log;
import com.amazon.ags.api.AGResponseCallback;
import com.amazon.ags.api.profiles.RequestPlayerProfileResponse;
import com.amazon.ags.jni.JniResponseHandler;

public class RequestLocalPlayerProfileJniResponseHandler extends JniResponseHandler implements AGResponseCallback<RequestPlayerProfileResponse> {
    private static final String TAG = RequestLocalPlayerProfileJniResponseHandler.class.getSimpleName();

    public RequestLocalPlayerProfileJniResponseHandler(int developerTag, long callbackPointer) {
        super(developerTag, callbackPointer);
    }

    @Override
    public void onComplete(RequestPlayerProfileResponse result) {
        if (result.isError()) {
            Log.d(TAG, "jniRequestPlayerProfile response - onFailure");
            ProfilesJni.getLocalPlayerProfileResponseFailure(this.m_CallbackPointer, result.getError().ordinal(), this.m_DeveloperTag);
        } else {
            Log.d(TAG, "jniRequestPlayerProfile response - onSuccess");
            ProfilesJni.getLocalPlayerProfileResponseSuccess(result, this.m_CallbackPointer, this.m_DeveloperTag);
        }
    }
}
