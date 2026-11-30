// decompiles every function in [lo,hi) into <outdir>/<block>.c per 64 KB block: DecompileRange.java outdir lo hi
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.io.*;
import java.util.*;

public class DecompileRange extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        long lo = Long.parseLong(a[1], 16), hi = Long.parseLong(a[2], 16);
        DecompInterface ifc = new DecompInterface();
        DecompileOptions decompileOptions = new DecompileOptions();
        decompileOptions.grabFromProgram(currentProgram);
        ifc.setOptions(decompileOptions);
        ifc.openProgram(currentProgram);
        try {
            PrintWriter out = null; long blk = -1;
            for (Function fn : currentProgram.getFunctionManager().getFunctions(toAddr(lo), true)) {
                long e = fn.getEntryPoint().getOffset();
                if (e >= hi) break;
                if (e >> 16 != blk) {
                    if (out != null) out.close();
                    blk = e >> 16;
                    out = new PrintWriter(new FileWriter(a[0] + "/" + Long.toHexString(blk) + ".c"));
                }
                DecompileResults res = ifc.decompileFunction(fn, 120, monitor);
                out.println("@@ " + fn.getName(true) + " @ " + fn.getEntryPoint() + " size " + fn.getBody().getNumAddresses());
                out.println(res.decompileCompleted() ? res.getDecompiledFunction().getC().replaceAll("\n\\s*\n", "\n") : "failed: " + res.getErrorMessage());
                out.flush();
            }
            if (out != null) out.close();
        } finally {
            ifc.dispose();
        }
    }
}
