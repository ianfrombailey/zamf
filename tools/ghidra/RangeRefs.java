// for each range "id lo hi" in a file, lists every function that references an address in [lo, hi), with the
// lowest address it references there: RangeRefs.java infile outfile
import ghidra.app.script.GhidraScript;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.TreeMap;

public class RangeRefs extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var refs = currentProgram.getReferenceManager();
        try (var out = new PrintWriter(args[1])) {
            for (String line : Files.readAllLines(Path.of(args[0]))) {
                String[] parts = line.trim().split("\\s+");
                if (parts.length < 3)
                    continue;
                var lo = toAddr(Long.parseLong(parts[1], 16));
                var hi = toAddr(Long.parseLong(parts[2], 16));
                var fns = new TreeMap<String, String>();
                var it = refs.getReferenceDestinationIterator(lo, true);
                while (it.hasNext()) {
                    var to = it.next();
                    if (to.compareTo(hi) >= 0)
                        break;
                    for (var ref : refs.getReferencesTo(to)) {
                        var fn = getFunctionContaining(ref.getFromAddress());
                        String key = fn == null ? "?" + ref.getFromAddress() : fn.getEntryPoint().toString();
                        fns.putIfAbsent(key, to.toString());
                    }
                }
                out.print(parts[0]);
                for (var e : fns.entrySet())
                    out.print(" " + e.getKey() + "@" + e.getValue());
                out.println();
            }
        }
    }
}
