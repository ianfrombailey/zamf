package com.amazon.ags.api;

public interface AmazonGamesCallback {
    void onServiceNotReady(AmazonGamesStatus amazonGamesStatus);

    void onServiceReady();
}
