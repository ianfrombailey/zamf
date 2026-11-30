// prints each function in a file (first column) with the addresses it calls, in order: CallTargets.java infile outfile
import ghidra.app.script.GhidraScript;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;

public class CallTargets extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var listing = currentProgram.getListing();
        try (var out = new PrintWriter(args[1])) {
            for (String line : Files.readAllLines(Path.of(args[0]))) {
                String a = line.trim().split(" ")[0];
                if (a.isEmpty())
                    continue;
                var fn = listing.getFunctionAt(toAddr(Long.parseLong(a, 16)));
                if (fn == null)
                    continue;
                var sb = new StringBuilder(a);
                for (var ins : listing.getInstructions(fn.getBody(), true)) {
                    if (!ins.getFlowType().isCall())
                        continue;
                    for (var f : ins.getFlows())
                        sb.append(' ').append(f);
                }
                out.println(sb);
            }
        }
    }
}
