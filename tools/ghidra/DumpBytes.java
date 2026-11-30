// writes the bytes of [lo,hi) to a file: DumpBytes.java out lo hi
import ghidra.app.script.GhidraScript;
import java.io.*;

public class DumpBytes extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        long lo = Long.parseLong(a[1], 16), hi = Long.parseLong(a[2], 16);
        byte[] buf = new byte[(int) (hi - lo)];
        for (long p = lo; p < hi; p += 0x1000) {
            int n = (int) Math.min(0x1000, hi - p);
            byte[] b = new byte[n];
            try { currentProgram.getMemory().getBytes(toAddr(p), b); } catch (Exception e) {}
            System.arraycopy(b, 0, buf, (int) (p - lo), n);
        }
        try (FileOutputStream f = new FileOutputStream(a[0])) { f.write(buf); }
    }
}
