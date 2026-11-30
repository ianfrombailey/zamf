// writes the disassembly of every function in [lo,hi) to a file: DisasmRange.java out lo hi
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import java.io.*;

public class DisasmRange extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        long lo = Long.parseLong(a[1], 16), hi = Long.parseLong(a[2], 16);
        try (PrintWriter w = new PrintWriter(new BufferedWriter(new FileWriter(a[0])))) {
            for (Function fn : currentProgram.getFunctionManager().getFunctions(toAddr(lo), true)) {
                if (fn.getEntryPoint().getOffset() >= hi) break;
                w.println("@@ " + fn.getName(true) + " @ " + fn.getEntryPoint());
                for (Instruction ins : currentProgram.getListing().getInstructions(fn.getBody(), true)) {
                    String extra = "";
                    for (var ref : ins.getReferencesFrom()) {
                        var data = getDataAt(ref.getToAddress());
                        if (data != null && data.getValue() instanceof String s)
                            extra = "  ; \"" + s.replace("\n","\\n") + "\"";
                        else if (ref.getReferenceType().isData())
                            extra = "  ; " + ref.getToAddress();
                        else if (ref.getReferenceType().isCall()) {
                            Function f = getFunctionAt(ref.getToAddress());
                            if (f != null) extra = "  ; " + f.getName();
                        }
                    }
                    w.println(ins.getAddress() + "  " + ins + extra);
                }
            }
        }
    }
}
