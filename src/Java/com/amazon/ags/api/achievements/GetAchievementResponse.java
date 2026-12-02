package com.amazon.ags.api.achievements;

import com.amazon.ags.api.RequestResponse;

public interface GetAchievementResponse extends RequestResponse {
    Achievement getAchievement();
}
