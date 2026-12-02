package com.jirbo.adcolony;

import android.os.Handler;
import android.os.Message;

class OnVCSuccessHandler extends Handler {
    OnVCSuccessHandler() {
    }

    @Override
    public void handleMessage(Message m) {
        AdColonyVideoAd ad = (AdColonyVideoAd) m.obj;
        int amount = AdColonyVideoAd.vc_amount;
        String name = AdColonyVideoAd.vc_name;
        new AdColonyDialog(amount + " " + name + ".", AdColonyDialog.post_popup, ad);
    }
}
