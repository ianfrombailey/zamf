package com.google.android.gms.maps.model;

import android.content.Context;
import android.content.res.TypedArray;
import android.os.Parcel;
import android.util.AttributeSet;
import com.google.android.gms.R;
import com.google.android.gms.internal.ae;
import com.google.android.gms.internal.cx;
import com.google.android.gms.internal.cy;
import com.google.android.gms.internal.w;
import com.google.android.gms.internal.x;

public final class CameraPosition implements ae {
    public static final CameraPositionCreator CREATOR = new CameraPositionCreator();
    private final int T;
    public final float bearing;
    public final LatLng target;
    public final float tilt;
    public final float zoom;

    public static final class Builder {
        private LatLng fK;
        private float fL;
        private float fM;
        private float fN;

        public Builder() {
        }

        public Builder(CameraPosition previous) {
            this.fK = previous.target;
            this.fL = previous.zoom;
            this.fM = previous.tilt;
            this.fN = previous.bearing;
        }

        public Builder bearing(float bearing) {
            this.fN = bearing;
            return this;
        }

        public CameraPosition build() {
            return new CameraPosition(this.fK, this.fL, this.fM, this.fN);
        }

        public Builder target(LatLng location) {
            this.fK = location;
            return this;
        }

        public Builder tilt(float tilt) {
            this.fM = tilt;
            return this;
        }

        public Builder zoom(float zoom) {
            this.fL = zoom;
            return this;
        }
    }

    CameraPosition(int versionCode, LatLng target, float zoom, float tilt, float bearing) {
        x.b(target, "null camera target");
        x.b(0.0f <= tilt && tilt <= 90.0f, "Tilt needs to be between 0 and 90 inclusive");
        this.T = versionCode;
        this.target = target;
        this.zoom = zoom;
        this.tilt = tilt + 0.0f;
        this.bearing = (((double) bearing) <= 0.0d ? (bearing % 360.0f) + 360.0f : bearing) % 360.0f;
    }

    public CameraPosition(LatLng target, float zoom, float tilt, float bearing) {
        this(1, target, zoom, tilt, bearing);
    }

    public static Builder builder() {
        return new Builder();
    }

    public static Builder builder(CameraPosition camera) {
        return new Builder(camera);
    }

    public static CameraPosition createFromAttributes(Context context, AttributeSet attrs) {
        if (attrs == null) {
            return null;
        }
        TypedArray typedArrayObtainAttributes = context.getResources().obtainAttributes(attrs, R.styleable.MapAttrs);
        LatLng latLng = new LatLng(typedArrayObtainAttributes.hasValue(2) ? typedArrayObtainAttributes.getFloat(2, 0.0f) : 0.0f, typedArrayObtainAttributes.hasValue(3) ? typedArrayObtainAttributes.getFloat(3, 0.0f) : 0.0f);
        Builder builder = builder();
        builder.target(latLng);
        if (typedArrayObtainAttributes.hasValue(5)) {
            builder.zoom(typedArrayObtainAttributes.getFloat(5, 0.0f));
        }
        if (typedArrayObtainAttributes.hasValue(1)) {
            builder.bearing(typedArrayObtainAttributes.getFloat(1, 0.0f));
        }
        if (typedArrayObtainAttributes.hasValue(4)) {
            builder.tilt(typedArrayObtainAttributes.getFloat(4, 0.0f));
        }
        return builder.build();
    }

    public static final CameraPosition fromLatLngZoom(LatLng target, float zoom) {
        return new CameraPosition(target, zoom, 0.0f, 0.0f);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public boolean equals(Object o) {
        if (this == o) {
            return true;
        }
        if (!(o instanceof CameraPosition)) {
            return false;
        }
        CameraPosition cameraPosition = (CameraPosition) o;
        return this.target.equals(cameraPosition.target) && Float.floatToIntBits(this.zoom) == Float.floatToIntBits(cameraPosition.zoom) && Float.floatToIntBits(this.tilt) == Float.floatToIntBits(cameraPosition.tilt) && Float.floatToIntBits(this.bearing) == Float.floatToIntBits(cameraPosition.bearing);
    }

    public int hashCode() {
        return w.hashCode(this.target, Float.valueOf(this.zoom), Float.valueOf(this.tilt), Float.valueOf(this.bearing));
    }

    public String toString() {
        return w.c(this).a("target", this.target).a("zoom", Float.valueOf(this.zoom)).a("tilt", Float.valueOf(this.tilt)).a("bearing", Float.valueOf(this.bearing)).toString();
    }

    public int u() {
        return this.T;
    }

    @Override
    public void writeToParcel(Parcel out, int flags) {
        if (cx.aV()) {
            cy.a(this, out, flags);
        } else {
            CameraPositionCreator.a(this, out, flags);
        }
    }
}
