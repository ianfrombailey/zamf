// lists functions marked as non-returning, with how many places call them.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;

public class NoReturn extends GhidraScript {
    @Override
    public void run() throws Exception {
        int n = 0;
        for (Function fn : currentProgram.getFunctionManager().getFunctions(true)) {
            if (!fn.hasNoReturn()) continue;
            n++;
            println(fn.getEntryPoint() + " " + fn.getName(true) + " refs=" + getReferencesTo(fn.getEntryPoint()).length);
        }
        println("non-returning: " + n);
    }
}
