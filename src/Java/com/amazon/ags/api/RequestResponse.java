package com.amazon.ags.api;

public interface RequestResponse {
    ErrorCode getError();

    Object[] getUserData();

    boolean isError();

    void setUserData(Object[] objArr);

    String toString();
}
