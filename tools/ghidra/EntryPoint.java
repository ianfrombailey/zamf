// prints the program's entry point address.
import ghidra.app.script.GhidraScript;

public class EntryPoint extends GhidraScript {
    @Override
    public void run() throws Exception {
        var it = currentProgram.getSymbolTable().getExternalEntryPointIterator();
        while (it.hasNext()) {
            var a = it.next();
            if (currentProgram.getMemory().getBlock(a) != null && currentProgram.getMemory().getBlock(a).isExecute()) {
                println(a.toString());
                return;
            }
        }
        println("none");
    }
}
