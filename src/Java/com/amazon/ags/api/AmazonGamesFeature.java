package com.amazon.ags.api;

import java.util.EnumSet;

public enum AmazonGamesFeature {
    Leaderboards,
    Achievements,
    Whispersync;

    public static EnumSet<AmazonGamesFeature> all() {
        return EnumSet.allOf(AmazonGamesFeature.class);
    }
}
