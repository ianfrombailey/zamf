package com.google.android.gms.location;

import android.os.SystemClock;
import com.google.android.gms.internal.cf;

public interface Geofence {
    public static final int GEOFENCE_TRANSITION_ENTER = 1;
    public static final int GEOFENCE_TRANSITION_EXIT = 2;
    public static final long NEVER_EXPIRE = -1;

    public static final class Builder {
        private String es = null;
        private int et = 0;
        private long eu = Long.MIN_VALUE;
        private short ev = -1;
        private double ew;
        private double ex;
        private float ey;

        public Geofence build() {
            if (this.es == null) {
                throw new IllegalArgumentException("Request ID not set.");
            }
            if (this.et == 0) {
                throw new IllegalArgumentException("Transitions types not set.");
            }
            if (this.eu == Long.MIN_VALUE) {
                throw new IllegalArgumentException("Expiration not set.");
            }
            if (this.ev == -1) {
                throw new IllegalArgumentException("Geofence region not set.");
            }
            return new cf(this.es, this.et, (short) 1, this.ew, this.ex, this.ey, this.eu);
        }

        public Builder setCircularRegion(double latitude, double longitude, float radius) {
            this.ev = (short) 1;
            this.ew = latitude;
            this.ex = longitude;
            this.ey = radius;
            return this;
        }

        public Builder setExpirationDuration(long durationMillis) {
            if (durationMillis < 0) {
                this.eu = -1L;
            } else {
                this.eu = SystemClock.elapsedRealtime() + durationMillis;
            }
            return this;
        }

        public Builder setRequestId(String requestId) {
            this.es = requestId;
            return this;
        }

        public Builder setTransitionTypes(int transitionTypes) {
            this.et = transitionTypes;
            return this;
        }
    }

    String getRequestId();
}
