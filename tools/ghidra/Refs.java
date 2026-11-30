// lists the instructions and data that reference each address given, with the function they sit in.
import ghidra.app.script.GhidraScript;

public class Refs extends GhidraScript {
    @Override
    public void run() throws Exception {
        for (String arg : getScriptArgs()) {
            var addr = toAddr(Long.parseLong(arg, 16));
            var refs = getReferencesTo(addr);
            println("@@ references to " + arg + ": " + refs.length);
            for (var ref : refs) {
                var from = ref.getFromAddress();
                var fn = getFunctionContaining(from);
                println("   " + from + "  " + ref.getReferenceType() + "  " + (fn != null ? fn.getName() + " @ " + fn.getEntryPoint() : ""));
            }
        }
    }
}
