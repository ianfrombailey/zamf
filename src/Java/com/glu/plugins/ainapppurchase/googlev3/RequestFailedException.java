package com.glu.plugins.ainapppurchase.googlev3;

public class RequestFailedException extends Exception {
    private static final long serialVersionUID = 7139226889661373201L;

    public RequestFailedException() {
    }

    public RequestFailedException(String message) {
        super(message);
    }

    public RequestFailedException(Throwable ex) {
        super(ex);
    }

    public RequestFailedException(String message, Throwable ex) {
        super(message, ex);
    }
}
