package com.flurry.android;

import java.io.DataInput;
import java.io.DataOutput;
import java.io.IOException;

public class FlurryFreqCapInfo {
    private String ef;
    private long eg;
    private long eh;
    private int ei;
    private int ej;
    private int ek;
    private int el;

    FlurryFreqCapInfo() {
    }

    FlurryFreqCapInfo(String str, long j, long j2, int i, int i2, int i3) {
        this.ef = str;
        this.eg = j;
        this.eh = j2;
        this.ej = i;
        this.ek = i2;
        this.el = i3;
        this.ei = 0;
    }

    FlurryFreqCapInfo(DataInput dataInput) throws IOException {
        this.ef = dataInput.readUTF();
        this.eg = dataInput.readLong();
        this.eh = dataInput.readLong();
        this.ei = dataInput.readInt();
        this.ej = dataInput.readInt();
        this.ek = dataInput.readInt();
        this.el = dataInput.readInt();
    }

    final void a(DataOutput dataOutput) throws IOException {
        dataOutput.writeUTF(this.ef);
        dataOutput.writeLong(this.eg);
        dataOutput.writeLong(this.eh);
        dataOutput.writeInt(this.ei);
        dataOutput.writeInt(this.ej);
        dataOutput.writeInt(this.ek);
        dataOutput.writeInt(this.el);
    }

    public FlurryFreqCapInfo getCopy() {
        FlurryFreqCapInfo flurryFreqCapInfo = new FlurryFreqCapInfo(getIdHash(), getServeTime(), getExpirationTime(), getNewCap(), getPreviousCap(), getPreviousCapType());
        flurryFreqCapInfo.setViews(getViews());
        return flurryFreqCapInfo;
    }

    public String getIdHash() {
        return this.ef;
    }

    public void setIdHash(String str) {
        this.ef = str;
    }

    public int getViews() {
        return this.ei;
    }

    public void setViews(int i) {
        this.ei = i;
    }

    public void updateViews() {
        this.ei++;
    }

    public int getNewCap() {
        return this.ej;
    }

    public int getPreviousCap() {
        return this.ek;
    }

    public int getPreviousCapType() {
        return this.el;
    }

    public long getExpirationTime() {
        return this.eh;
    }

    public long getServeTime() {
        return this.eg;
    }
}
