package com.google.android.gms.maps;

import android.content.Context;
import android.content.res.TypedArray;
import android.os.Parcel;
import android.util.AttributeSet;
import com.google.android.gms.R;
import com.google.android.gms.internal.ae;
import com.google.android.gms.internal.ci;
import com.google.android.gms.internal.cj;
import com.google.android.gms.internal.cx;
import com.google.android.gms.maps.model.CameraPosition;

public final class GoogleMapOptions implements ae {
    public static final GoogleMapOptionsCreator CREATOR = new GoogleMapOptionsCreator();
    private final int T;
    private Boolean fi;
    private Boolean fj;
    private int fk;
    private CameraPosition fl;
    private Boolean fm;
    private Boolean fn;
    private Boolean fo;
    private Boolean fp;
    private Boolean fq;
    private Boolean fr;

    public GoogleMapOptions() {
        this.fk = -1;
        this.T = 1;
    }

    GoogleMapOptions(int versionCode, byte zOrderOnTop, byte useViewLifecycleInFragment, int mapType, CameraPosition camera, byte zoomControlsEnabled, byte compassEnabled, byte scrollGesturesEnabled, byte zoomGesturesEnabled, byte tiltGesturesEnabled, byte rotateGesturesEnabled) {
        this.fk = -1;
        this.T = versionCode;
        this.fi = cj.a(zOrderOnTop);
        this.fj = cj.a(useViewLifecycleInFragment);
        this.fk = mapType;
        this.fl = camera;
        this.fm = cj.a(zoomControlsEnabled);
        this.fn = cj.a(compassEnabled);
        this.fo = cj.a(scrollGesturesEnabled);
        this.fp = cj.a(zoomGesturesEnabled);
        this.fq = cj.a(tiltGesturesEnabled);
        this.fr = cj.a(rotateGesturesEnabled);
    }

    public static GoogleMapOptions createFromAttributes(Context context, AttributeSet attrs) {
        if (attrs == null) {
            return null;
        }
        TypedArray typedArrayObtainAttributes = context.getResources().obtainAttributes(attrs, R.styleable.MapAttrs);
        GoogleMapOptions googleMapOptions = new GoogleMapOptions();
        if (typedArrayObtainAttributes.hasValue(0)) {
            googleMapOptions.mapType(typedArrayObtainAttributes.getInt(0, -1));
        }
        if (typedArrayObtainAttributes.hasValue(13)) {
            googleMapOptions.zOrderOnTop(typedArrayObtainAttributes.getBoolean(13, false));
        }
        if (typedArrayObtainAttributes.hasValue(12)) {
            googleMapOptions.useViewLifecycleInFragment(typedArrayObtainAttributes.getBoolean(12, false));
        }
        if (typedArrayObtainAttributes.hasValue(6)) {
            googleMapOptions.compassEnabled(typedArrayObtainAttributes.getBoolean(6, true));
        }
        if (typedArrayObtainAttributes.hasValue(7)) {
            googleMapOptions.rotateGesturesEnabled(typedArrayObtainAttributes.getBoolean(7, true));
        }
        if (typedArrayObtainAttributes.hasValue(8)) {
            googleMapOptions.scrollGesturesEnabled(typedArrayObtainAttributes.getBoolean(8, true));
        }
        if (typedArrayObtainAttributes.hasValue(9)) {
            googleMapOptions.tiltGesturesEnabled(typedArrayObtainAttributes.getBoolean(9, true));
        }
        if (typedArrayObtainAttributes.hasValue(11)) {
            googleMapOptions.zoomGesturesEnabled(typedArrayObtainAttributes.getBoolean(11, true));
        }
        if (typedArrayObtainAttributes.hasValue(10)) {
            googleMapOptions.zoomControlsEnabled(typedArrayObtainAttributes.getBoolean(10, true));
        }
        googleMapOptions.camera(CameraPosition.createFromAttributes(context, attrs));
        typedArrayObtainAttributes.recycle();
        return googleMapOptions;
    }

    public byte aG() {
        return cj.b(this.fi);
    }

    public byte aH() {
        return cj.b(this.fj);
    }

    public byte aI() {
        return cj.b(this.fm);
    }

    public byte aJ() {
        return cj.b(this.fn);
    }

    public byte aK() {
        return cj.b(this.fo);
    }

    public byte aL() {
        return cj.b(this.fp);
    }

    public byte aM() {
        return cj.b(this.fq);
    }

    public byte aN() {
        return cj.b(this.fr);
    }

    public GoogleMapOptions camera(CameraPosition camera) {
        this.fl = camera;
        return this;
    }

    public GoogleMapOptions compassEnabled(boolean enabled) {
        this.fn = Boolean.valueOf(enabled);
        return this;
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public CameraPosition getCamera() {
        return this.fl;
    }

    public Boolean getCompassEnabled() {
        return this.fn;
    }

    public int getMapType() {
        return this.fk;
    }

    public Boolean getRotateGesturesEnabled() {
        return this.fr;
    }

    public Boolean getScrollGesturesEnabled() {
        return this.fo;
    }

    public Boolean getTiltGesturesEnabled() {
        return this.fq;
    }

    public Boolean getUseViewLifecycleInFragment() {
        return this.fj;
    }

    public Boolean getZOrderOnTop() {
        return this.fi;
    }

    public Boolean getZoomControlsEnabled() {
        return this.fm;
    }

    public Boolean getZoomGesturesEnabled() {
        return this.fp;
    }

    public GoogleMapOptions mapType(int mapType) {
        this.fk = mapType;
        return this;
    }

    public GoogleMapOptions rotateGesturesEnabled(boolean enabled) {
        this.fr = Boolean.valueOf(enabled);
        return this;
    }

    public GoogleMapOptions scrollGesturesEnabled(boolean enabled) {
        this.fo = Boolean.valueOf(enabled);
        return this;
    }

    public GoogleMapOptions tiltGesturesEnabled(boolean enabled) {
        this.fq = Boolean.valueOf(enabled);
        return this;
    }

    public int u() {
        return this.T;
    }

    public GoogleMapOptions useViewLifecycleInFragment(boolean useViewLifecycleInFragment) {
        this.fj = Boolean.valueOf(useViewLifecycleInFragment);
        return this;
    }

    @Override
    public void writeToParcel(Parcel out, int flags) {
        if (cx.aV()) {
            ci.a(this, out, flags);
        } else {
            GoogleMapOptionsCreator.a(this, out, flags);
        }
    }

    public GoogleMapOptions zOrderOnTop(boolean zOrderOnTop) {
        this.fi = Boolean.valueOf(zOrderOnTop);
        return this;
    }

    public GoogleMapOptions zoomControlsEnabled(boolean enabled) {
        this.fm = Boolean.valueOf(enabled);
        return this;
    }

    public GoogleMapOptions zoomGesturesEnabled(boolean enabled) {
        this.fp = Boolean.valueOf(enabled);
        return this;
    }
}
