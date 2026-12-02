package com.google.android.gms.internal;

import com.google.android.gms.appstate.AppState;

public final class c extends j implements AppState {
    public c(k kVar, int i) {
        super(kVar, i);
    }

    public AppState a() {
        return new b(this);
    }

    @Override
    public boolean equals(Object obj) {
        return b.a(this, obj);
    }

    @Override
    public Object freeze() {
        return a();
    }

    @Override
    public byte[] getConflictData() {
        return getByteArray("conflict_data");
    }

    @Override
    public String getConflictVersion() {
        return getString("conflict_version");
    }

    @Override
    public int getKey() {
        return getInteger("key");
    }

    @Override
    public byte[] getLocalData() {
        return getByteArray("local_data");
    }

    @Override
    public String getLocalVersion() {
        return getString("local_version");
    }

    @Override
    public boolean hasConflict() {
        return !d("conflict_version");
    }

    @Override
    public int hashCode() {
        return b.a(this);
    }

    public String toString() {
        return b.b(this);
    }
}
