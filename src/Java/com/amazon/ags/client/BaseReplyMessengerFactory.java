package com.amazon.ags.client;

import android.content.Context;
import android.os.Handler;
import android.os.Message;
import android.os.Messenger;
import android.util.Log;
import com.amazon.ags.api.RequestResponse;
import com.amazon.ags.overlay.PopUpManager;

public abstract class BaseReplyMessengerFactory<T extends RequestResponse> {
    private static final String FEATURE_NAME = "GC";
    private static final String TAG = "GC_" + BaseReplyMessengerFactory.class.getSimpleName();
    protected final PopUpManager popUpManager = PopUpManager.getInstance();

    protected abstract T processMessage(Message message);

    public BaseReplyMessengerFactory(Context context) {
    }

    public final Messenger getReplyHandleMessenger(GCResponseHandleImpl<T> handle) {
        return new Messenger(new ServiceHandleHandler(handle));
    }

    private class ServiceHandleHandler extends Handler {
        private GCResponseHandleImpl<T> handle;

        public ServiceHandleHandler(GCResponseHandleImpl<T> handle) {
            Log.d(BaseReplyMessengerFactory.TAG, "Constructing a ServiceHandleHandler for the outgoing asynchronous event");
            this.handle = handle;
        }

        @Override
        public void handleMessage(Message msg) {
            T requestResponseProcessMessage = BaseReplyMessengerFactory.this.processMessage(msg);
            if (requestResponseProcessMessage != null && this.handle != null) {
                Log.d(BaseReplyMessengerFactory.TAG, "Setting handle data with response: " + requestResponseProcessMessage.toString());
                this.handle.setResponse(requestResponseProcessMessage);
            }
        }
    }
}
