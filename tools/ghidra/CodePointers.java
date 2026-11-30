// lists every aligned word in [lo, hi) that holds the entry of a function: CodePointers.java out lo hi
// each line: the word's address, then the function. vtables show up as runs of these.
import ghidra.app.script.GhidraScript;
import java.io.PrintWriter;

public class CodePointers extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var memory = currentProgram.getMemory();
        var listing = currentProgram.getListing();
        long lo = Long.parseLong(args[1], 16);
        long hi = Long.parseLong(args[2], 16);
        try (var out = new PrintWriter(args[0])) {
            var text = memory.getBlock(".text");
            for (long a = lo; a < hi; a += 4) {
                var at = toAddr(a);
                if (!memory.contains(at))
                    continue;
                long word;
                try {
                    word = memory.getInt(at) & 0xffffffffL;
                } catch (Exception e) {
                    continue;
                }
                var target = toAddr(word);
                if (text == null || !text.contains(target))
                    continue;
                if (listing.getFunctionAt(target) != null)
                    out.println(Long.toHexString(a) + " " + Long.toHexString(word));
            }
        }
    }
}
