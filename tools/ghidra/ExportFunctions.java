// writes every function in an executable block (minus .plt thunks and externals) to the csv path given as the
// script argument.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import java.io.PrintWriter;

public class ExportFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        try (PrintWriter out = new PrintWriter(getScriptArgs()[0])) {
            out.println("address,size,source,name");
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                var block = currentProgram.getMemory().getBlock(f.getEntryPoint());
                if (block == null || !block.isExecute() || block.getName().equals(".plt") || f.isThunk())
                    continue;
                out.printf("%s,%d,%s,\"%s\"%n", f.getEntryPoint(), f.getBody().getNumAddresses(),
                    f.getSymbol().getSource(), f.getName(true).replace("\"", "'"));
            }
        }
    }
}
