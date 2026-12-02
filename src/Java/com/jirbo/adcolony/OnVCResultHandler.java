package com.jirbo.adcolony;

import android.os.Handler;
import android.os.Message;

class OnVCResultHandler extends Handler {
    OnVCResultHandler() {
    }

    @Override
    public void handleMessage(Message m) {
        if (!AdColony.activity().isFinishing()) {
            AdColony.onV4VCResult(m.what);
        }
    }
}
