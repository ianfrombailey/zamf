// dumps the references of every function in [lo, hi): RefGraph.java out lo hi
// "F addr size" starts a function. "> C|D target" are its calls and data references in order. "< from" are the
// places referencing it: a function entry, or "?addr" for data such as a vtable slot.
import ghidra.app.script.GhidraScript;
import java.io.PrintWriter;

public class RefGraph extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var listing = currentProgram.getListing();
        var lo = toAddr(Long.parseLong(args[1], 16));
        var hi = toAddr(Long.parseLong(args[2], 16));
        try (var out = new PrintWriter(args[0])) {
            for (var fn : listing.getFunctions(lo, true)) {
                if (fn.getEntryPoint().compareTo(hi) >= 0)
                    break;
                out.println("F " + fn.getEntryPoint() + " " + fn.getBody().getNumAddresses());
                for (var ins : listing.getInstructions(fn.getBody(), true)) {
                    for (var ref : ins.getReferencesFrom()) {
                        var to = ref.getToAddress();
                        if (!to.isMemoryAddress() || fn.getBody().contains(to))
                            continue;
                        out.println("> " + (ref.getReferenceType().isCall() || ref.getReferenceType().isJump() ? "C " : "D ") + to);
                    }
                }
                for (var ref : getReferencesTo(fn.getEntryPoint())) {
                    var from = getFunctionContaining(ref.getFromAddress());
                    out.println("< " + (from == null ? "?" + ref.getFromAddress() : from.getEntryPoint().toString()));
                }
            }
        }
    }
}
