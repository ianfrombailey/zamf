package com.flurry.android;

import java.io.DataInput;
import java.io.DataOutput;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

final class cz {
    private static int fb = 1;
    private final int fc;
    private final long fd;
    private final String fe;
    private List<bu> ff;

    cz(long j, String str) {
        int i = fb;
        fb = i + 1;
        this.fc = i;
        this.fd = j;
        this.fe = str;
        this.ff = new ArrayList();
    }

    cz(DataInput dataInput) throws IOException {
        this.fc = dataInput.readInt();
        this.fd = dataInput.readLong();
        this.fe = dataInput.readUTF();
        this.ff = new ArrayList();
        short s = dataInput.readShort();
        for (short s2 = 0; s2 < s; s2 = (short) (s2 + 1)) {
            this.ff.add(new bu(dataInput));
        }
    }

    final void a(bu buVar) {
        this.ff.add(buVar);
    }

    final void a(DataOutput dataOutput) throws IOException {
        dataOutput.writeInt(this.fc);
        dataOutput.writeLong(this.fd);
        dataOutput.writeUTF(this.fe);
        dataOutput.writeShort(this.ff.size());
        Iterator<bu> it = this.ff.iterator();
        while (it.hasNext()) {
            it.next().a(dataOutput);
        }
    }

    final int getIndex() {
        return this.fc;
    }

    final String at() {
        return this.fe;
    }

    final long au() {
        return this.fd;
    }

    final List<bu> av() {
        return this.ff;
    }
}
