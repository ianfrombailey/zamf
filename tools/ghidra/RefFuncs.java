// for each address in a file (one per line), lists the functions that reference it, skipping functions of the
// given sizes: RefFuncs.java infile outfile skipsize...
import ghidra.app.script.GhidraScript;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.HashSet;
import java.util.TreeSet;

public class RefFuncs extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var skip = new HashSet<Long>();
        for (int i = 2; i < args.length; i++)
            skip.add(Long.parseLong(args[i]));
        try (var out = new PrintWriter(args[1])) {
            for (String line : Files.readAllLines(Path.of(args[0]))) {
                line = line.trim();
                if (line.isEmpty())
                    continue;
                var fns = new TreeSet<String>();
                for (var ref : getReferencesTo(toAddr(Long.parseLong(line, 16)))) {
                    var fn = getFunctionContaining(ref.getFromAddress());
                    if (fn == null) {
                        fns.add("?" + ref.getFromAddress());
                        continue;
                    }
                    if (skip.contains(fn.getBody().getNumAddresses()))
                        continue;
                    fns.add(fn.getEntryPoint() + ":" + fn.getBody().getNumAddresses());
                }
                out.println(line + " " + String.join(" ", fns));
            }
        }
    }
}
