// prints the call tree under a function: Callees.java <addr> [depth]. each function is expanded once; repeats
// are marked with "^". sizes are in bytes.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.util.HashSet;
import java.util.Set;

public class Callees extends GhidraScript {
    private final Set<Function> seen = new HashSet<>();

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        int depth = args.length > 1 ? Integer.parseInt(args[1]) : 2;
        walk(getFunctionContaining(toAddr(Long.parseLong(args[0], 16))), 0, depth);
    }

    private void walk(Function fn, int level, int depth) throws Exception {
        boolean again = !seen.add(fn);
        println("  ".repeat(level) + fn.getEntryPoint() + " " + fn.getBody().getNumAddresses() + " " + fn.getName(true) + (again ? " ^" : ""));
        if (again || level >= depth) return;
        var calls = new java.util.TreeMap<Long, Function>();
        for (var ins : currentProgram.getListing().getInstructions(fn.getBody(), true)) {
            if (!ins.getFlowType().isCall()) continue;
            for (var to : ins.getFlows()) {
                Function callee = getFunctionAt(to);
                if (callee != null) calls.putIfAbsent(ins.getAddress().getOffset(), callee);
            }
        }
        for (Function callee : calls.values()) walk(callee, level + 1, depth);
    }
}
