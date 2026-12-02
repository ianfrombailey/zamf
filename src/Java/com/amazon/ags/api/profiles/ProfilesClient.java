package com.amazon.ags.api.profiles;

import com.amazon.ags.api.AGResponseHandle;

public interface ProfilesClient {
    AGResponseHandle<RequestPlayerProfileResponse> getLocalPlayerProfile(Object... objArr);
}
