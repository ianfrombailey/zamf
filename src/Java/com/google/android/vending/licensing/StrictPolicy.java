package com.google.android.vending.licensing;

public class StrictPolicy implements Policy {
    private int mLastResponse = Policy.RETRY;

    @Override
    public void processServerResponse(int response, ResponseData rawData) {
        this.mLastResponse = response;
    }

    @Override
    public boolean allowAccess() {
        return this.mLastResponse == 256;
    }
}
