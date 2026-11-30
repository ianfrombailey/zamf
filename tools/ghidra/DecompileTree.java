// decompiles every function under a root to a file: DecompileTree.java <out file> <depth> <addr>...
// functions in the excluded library ranges of tools/progress.py are listed but not decompiled or followed.
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.io.PrintWriter;
import java.util.*;

public class DecompileTree extends GhidraScript {
    private static final long[][] EXCLUDED = {
    };

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        int depth = Integer.parseInt(args[1]);
        DecompInterface ifc = new DecompInterface();
        DecompileOptions decompileOptions = new DecompileOptions();
        decompileOptions.grabFromProgram(currentProgram);
        ifc.setOptions(decompileOptions);
        ifc.openProgram(currentProgram);
        try {
            Set<Function> seen = new HashSet<>();
            Deque<Object[]> work = new ArrayDeque<>();
            for (int i = 2; i < args.length; i++) work.add(new Object[] {getFunctionContaining(toAddr(Long.parseLong(args[i], 16))), 0});
            try (PrintWriter out = new PrintWriter(args[0])) {
                while (!work.isEmpty()) {
                    Object[] item = work.poll();
                    Function fn = (Function) item[0];
                    int level = (Integer) item[1];
                    if (fn == null || !seen.add(fn)) continue;
                    long a = fn.getEntryPoint().getOffset();
                    if (excluded(a)) {
                        out.println("@@ " + fn.getName(true) + " @ " + fn.getEntryPoint() + " (library)");
                        continue;
                    }
                    DecompileResults res = ifc.decompileFunction(fn, 120, monitor);
                    out.println("@@ " + fn.getName(true) + " @ " + fn.getEntryPoint() + " size " + fn.getBody().getNumAddresses());
                    out.println(res.decompileCompleted() ? res.getDecompiledFunction().getC().replaceAll("\n\\s*\n", "\n") : "failed: " + res.getErrorMessage());
                    if (level >= depth) continue;
                    for (var ins : currentProgram.getListing().getInstructions(fn.getBody(), true))
                        if (ins.getFlowType().isCall())
                            for (var to : ins.getFlows()) {
                                Function callee = getFunctionAt(to);
                                if (callee != null && callee.getBody().getNumAddresses() > 24) work.add(new Object[] {callee, level + 1});
                            }
                }
            }
            println("decompiled " + seen.size());
        } finally {
            ifc.dispose();
        }
    }

    private boolean excluded(long a) {
        for (long[] r : EXCLUDED) if (a >= r[0] && a < r[1]) return true;
        return false;
    }
}
