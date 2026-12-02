package com.glu.plugins.aads.playhaven;

import android.app.Activity;
import android.view.KeyEvent;
import com.glu.plugins.aads._amiscutils.IndeterminateProgressBar;
import com.playhaven.src.common.PHAPIRequest;
import com.playhaven.src.publishersdk.content.PHContent;
import com.playhaven.src.publishersdk.content.PHPublisherContentRequest;
import org.json.JSONObject;
import org.slf4j.ext.XLogger;
import org.slf4j.ext.XLoggerFactory;

public class SynchronousShowRequest {
    private boolean _completed;
    private final XLogger _log = XLoggerFactory.getXLogger(getClass());
    private final IndeterminateProgressBar _progessBar;
    private final PHPublisherContentRequest _request;

    private SynchronousShowRequest(Activity activity, PHPublisherContentRequest request) {
        this._request = request;
        this._request.setOnContentListener(new ContentDelegate());
        this._request.setOnFailureListener(new FailureDelegate());
        this._progessBar = new IndeterminateProgressBar(activity);
    }

    public static SynchronousShowRequest send(Activity activity, PHPublisherContentRequest request) {
        SynchronousShowRequest ret = new SynchronousShowRequest(activity, request);
        ret.onStartProgress();
        ret.send();
        return ret;
    }

    public synchronized boolean isCompleted() {
        return this._completed;
    }

    public synchronized boolean onKeyDown(Activity activity, int keyCode, KeyEvent keyEvent) {
        boolean z;
        if (isCompleted()) {
            z = false;
        } else {
            if (keyCode == 4) {
                this._log.debug("Cancelling request");
                this._request.cancel();
                onStopProgress();
                onCompleted();
            }
            z = true;
        }
        return z;
    }

    public synchronized boolean onKeyUp(Activity activity, int keyCode, KeyEvent keyEvent) {
        return !isCompleted();
    }

    private void send() {
        this._request.send();
    }

    private synchronized void onStartProgress() {
        this._log.debug("Start progress bar");
        this._progessBar.start();
    }

    private synchronized void onStopProgress() {
        this._log.debug("Stop progress bar");
        this._progessBar.stop();
    }

    private synchronized void onCompleted() {
        this._log.debug("Completed. State: {}", this._request.getCurrentState());
        this._completed = true;
    }

    private class ContentDelegate implements PHPublisherContentRequest.ContentDelegate {
        private ContentDelegate() {
        }

        @Override
        public void willGetContent(PHPublisherContentRequest phPublisherContentRequest) {
            SynchronousShowRequest.this._log.entry(new Object[0]);
        }

        @Override
        public void willDisplayContent(PHPublisherContentRequest phPublisherContentRequest, PHContent phContent) {
            SynchronousShowRequest.this._log.entry(new Object[0]);
            SynchronousShowRequest.this.onStopProgress();
        }

        @Override
        public void didDisplayContent(PHPublisherContentRequest phPublisherContentRequest, PHContent phContent) {
            SynchronousShowRequest.this._log.entry(new Object[0]);
        }

        @Override
        public void didDismissContent(PHPublisherContentRequest phPublisherContentRequest, PHPublisherContentRequest.PHDismissType phDismissType) {
            SynchronousShowRequest.this.onCompleted();
        }

        @Override
        public void requestSucceeded(PHAPIRequest phapiRequest, JSONObject jsonObject) {
            SynchronousShowRequest.this._log.entry(new Object[0]);
        }

        @Override
        public void requestFailed(PHAPIRequest phapiRequest, Exception e) {
            SynchronousShowRequest.this._log.error("requestFailed()", (Throwable) e);
        }
    }

    private class FailureDelegate implements PHPublisherContentRequest.FailureDelegate {
        private FailureDelegate() {
        }

        @Override
        public void didFail(PHPublisherContentRequest phPublisherContentRequest, String s) {
            SynchronousShowRequest.this._log.error("didFail(): {}, {}", phPublisherContentRequest, s);
            SynchronousShowRequest.this.onStopProgress();
            SynchronousShowRequest.this.onCompleted();
        }

        @Override
        public void contentDidFail(PHPublisherContentRequest phPublisherContentRequest, Exception e) {
            String m = String.format("contentDidFail(): %s", phPublisherContentRequest);
            SynchronousShowRequest.this._log.error(m, (Throwable) e);
        }
    }
}
