// decompiles a function after turning every bl whose target is inside the same function into a branch (gcc uses
// thumb bl as a long jump in big functions). the change is made in a transaction that is rolled back.
// args: <function address hex>
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;

public class DecompileFlow extends GhidraScript {
    @Override
    public void run() throws Exception {
        Function fn = getFunctionContaining(toAddr(Long.parseLong(getScriptArgs()[0], 16)));
        int tx = currentProgram.startTransaction("flow");
        try {
            int n = 0;
            for (Instruction ins : currentProgram.getListing().getInstructions(fn.getBody(), true)) {
                if (!ins.getMnemonicString().equals("bl"))
                    continue;
                for (Address t : ins.getFlows()) {
                    if (fn.getBody().contains(t) && !t.equals(fn.getEntryPoint())) {
                        ins.setFlowOverride(FlowOverride.BRANCH);
                        n++;
                    }
                }
            }
            println("@@ " + n + " bl overridden");
            DecompInterface ifc = new DecompInterface();
            DecompileOptions options = new DecompileOptions();
            options.grabFromProgram(currentProgram);
            ifc.setOptions(options);
            ifc.openProgram(currentProgram);
            try {
                DecompileResults res = ifc.decompileFunction(fn, 300, monitor);
                println("@@ " + fn.getName(true) + " @ " + fn.getEntryPoint());
                String c = res.decompileCompleted() ? res.getDecompiledFunction().getC() : "@@ failed: " + res.getErrorMessage();
                for (String line : c.split("\n"))
                    println(line);
            } finally {
                ifc.dispose();
            }
        } finally {
            currentProgram.endTransaction(tx, false);
        }
    }
}
