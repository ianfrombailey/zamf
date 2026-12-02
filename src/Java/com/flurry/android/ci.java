package com.flurry.android;

import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.IOException;

final class ci {
    private int dO;
    private String eA;
    private Throwable eB;
    private long ex;
    private String ey;
    private String ez;

    public ci(int i, long j, String str, String str2, String str3, Throwable th) {
        this.dO = i;
        this.ex = j;
        this.ey = str;
        this.ez = str2;
        this.eA = str3;
        this.eB = th;
    }

    public final byte[] getBytes() {
        DataOutputStream dataOutputStream = null;
        byte[] byteArray;
        try {
            ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
            dataOutputStream = new DataOutputStream(byteArrayOutputStream);
            dataOutputStream.writeShort(this.dO);
            dataOutputStream.writeLong(this.ex);
            dataOutputStream.writeUTF(this.ey);
            dataOutputStream.writeUTF(this.ez);
            dataOutputStream.writeUTF(this.eA);
            if (this.eB != null) {
                if (this.ey == "uncaught") {
                    dataOutputStream.writeByte(3);
                } else {
                    dataOutputStream.writeByte(2);
                }
                dataOutputStream.writeByte(2);
                StringBuilder sb = new StringBuilder("");
                String property = System.getProperty("line.separator");
                for (StackTraceElement stackTraceElement : this.eB.getStackTrace()) {
                    sb.append(stackTraceElement);
                    sb.append(property);
                }
                if (this.eB.getCause() != null) {
                    sb.append(property);
                    sb.append("Caused by: ");
                    for (StackTraceElement stackTraceElement2 : this.eB.getCause().getStackTrace()) {
                        sb.append(stackTraceElement2);
                        sb.append(property);
                    }
                }
                byte[] bytes = sb.toString().getBytes();
                dataOutputStream.writeInt(bytes.length);
                dataOutputStream.write(bytes);
            } else {
                dataOutputStream.writeByte(1);
                dataOutputStream.writeByte(0);
            }
            dataOutputStream.flush();
            byteArray = byteArrayOutputStream.toByteArray();
        } catch (IOException e) {
            byteArray = new byte[0];
        } finally {
            bd.a(dataOutputStream);
        }
        return byteArray;
    }

    public final String am() {
        return this.ey;
    }
}
