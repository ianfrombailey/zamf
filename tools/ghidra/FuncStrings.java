// lists each function in [lo,hi) with the strings it references: FuncStrings.java lo hi
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.StringDataInstance;

public class FuncStrings extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var lo = toAddr(Long.parseLong(args[0], 16));
        var hi = toAddr(Long.parseLong(args[1], 16));
        var listing = currentProgram.getListing();
        for (var fn : listing.getFunctions(lo, true)) {
            if (fn.getEntryPoint().compareTo(hi) >= 0)
                break;
            var sb = new StringBuilder();
            for (var ins : listing.getInstructions(fn.getBody(), true)) {
                for (var ref : ins.getReferencesFrom()) {
                    var data = listing.getDataAt(ref.getToAddress());
                    if (data == null || !data.hasStringValue())
                        continue;
                    String s = StringDataInstance.getStringDataInstance(data).getStringValue();
                    if (s != null && s.length() > 2)
                        sb.append(" \"").append(s.length() > 40 ? s.substring(0, 40) : s).append("\"");
                }
            }
            println(fn.getEntryPoint() + " " + fn.getBody().getNumAddresses() + sb);
        }
    }
}
