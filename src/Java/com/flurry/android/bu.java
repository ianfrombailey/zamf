package com.flurry.android;

import java.io.DataInput;
import java.io.DataOutput;
import java.io.IOException;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

final class bu {
    private static List<String> dX = Arrays.asList("requested", "filled", "unfilled", "rendered", "clicked", "videoStart", "videoCompleted", "videoProgressed", "sentToUrl", "adClosed", "adWillClose", "renderFailed", "requestAdComponents", "urlVerified", "capExhausted", "capNotExhausted");
    private final Map<String, String> bv;
    private final String dY;
    private final boolean dZ;
    private final long ea;

    bu(String str, boolean z, long j, Map<String, String> map) {
        if (!dX.contains(str)) {
            db.c("FlurryAgent", "AdEvent initialized with unrecognized type: " + str);
        }
        this.dY = str;
        this.dZ = z;
        this.ea = j;
        if (map == null) {
            this.bv = new HashMap();
        } else {
            this.bv = map;
        }
    }

    bu(DataInput dataInput) throws IOException {
        this.dY = dataInput.readUTF();
        this.dZ = dataInput.readBoolean();
        this.ea = dataInput.readLong();
        this.bv = new HashMap();
        short s = dataInput.readShort();
        for (short s2 = 0; s2 < s; s2 = (short) (s2 + 1)) {
            this.bv.put(dataInput.readUTF(), dataInput.readUTF());
        }
    }

    final void a(DataOutput dataOutput) throws IOException {
        dataOutput.writeUTF(this.dY);
        dataOutput.writeBoolean(this.dZ);
        dataOutput.writeLong(this.ea);
        dataOutput.writeShort(this.bv.size());
        for (Map.Entry<String, String> entry : this.bv.entrySet()) {
            dataOutput.writeUTF(entry.getKey());
            dataOutput.writeUTF(entry.getValue());
        }
    }

    final String getType() {
        return this.dY;
    }

    final boolean ai() {
        return this.dZ;
    }

    final long M() {
        return this.ea;
    }

    final Map<String, String> getParams() {
        return this.bv;
    }
}
