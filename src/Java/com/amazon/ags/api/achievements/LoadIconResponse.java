package com.amazon.ags.api.achievements;

import com.amazon.ags.api.RequestResponse;

public interface LoadIconResponse extends RequestResponse {
    byte[] getImage();
}
