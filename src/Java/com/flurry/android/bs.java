package com.flurry.android;

import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.util.Map;

final class bs {
    private int dO;
    private String dP;
    private Map<String, String> dQ;
    private long dR;
    private boolean dS;
    private long dT;

    public bs(int i, String str, Map<String, String> map, long j, boolean z) {
        this.dO = i;
        this.dP = str;
        this.dQ = map;
        this.dR = j;
        this.dS = z;
    }

    public final boolean w(String str) {
        return this.dS && this.dT == 0 && this.dP.equals(str);
    }

    public final void c(long j) {
        this.dT = j - this.dR;
        db.c("FlurryAgent", "Ended event '" + this.dP + "' (" + this.dR + ") after " + this.dT + "ms");
    }

    public final void d(Map<String, String> map) {
        if (this.dQ == null || this.dQ.size() == 0) {
            this.dQ = map;
            return;
        }
        for (Map.Entry<String, String> entry : map.entrySet()) {
            if (this.dQ.containsKey(entry.getKey())) {
                this.dQ.remove(entry.getKey());
                this.dQ.put(entry.getKey(), entry.getValue());
            } else {
                this.dQ.put(entry.getKey(), entry.getValue());
            }
        }
    }

    public final Map<String, String> getParameters() {
        return this.dQ;
    }

    public final void e(Map<String, String> map) {
        this.dQ = map;
    }

    public final byte[] getBytes() {
        DataOutputStream dataOutputStream = null;
        byte[] byteArray;
        try {
            ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
            dataOutputStream = new DataOutputStream(byteArrayOutputStream);
            dataOutputStream.writeShort(this.dO);
            dataOutputStream.writeUTF(this.dP);
            if (this.dQ == null) {
                dataOutputStream.writeShort(0);
            } else {
                dataOutputStream.writeShort(this.dQ.size());
                for (Map.Entry<String, String> entry : this.dQ.entrySet()) {
                    dataOutputStream.writeUTF(bd.sanitize(entry.getKey()));
                    dataOutputStream.writeUTF(bd.sanitize(entry.getValue()));
                }
            }
            dataOutputStream.writeLong(this.dR);
            dataOutputStream.writeLong(this.dT);
            dataOutputStream.flush();
            byteArray = byteArrayOutputStream.toByteArray();
        } catch (IOException e) {
            byteArray = new byte[0];
        } finally {
            bd.a(dataOutputStream);
        }
        return byteArray;
    }
}
