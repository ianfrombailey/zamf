package com.glu.blammo;

import com.glu.plugins.aads.playhaven.PlayHavenCallbacks;

// the game does nothing when playhaven asks it to make a purchase.
public class PlayhavenCallbacksBlammo implements PlayHavenCallbacks {
    @Override
    public void onPlayHavenShouldMakePurchase(String product) {
    }
}
