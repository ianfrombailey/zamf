// prints each call site of the given function addresses with the bl targets in the 10 instructions before it.
// used to tell template copies apart by the class getter called right before them.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Instruction;

public class CallContext extends GhidraScript {
    @Override
    public void run() throws Exception {
        var listing = currentProgram.getListing();
        for (String arg : getScriptArgs()) {
            var addr = toAddr(Long.parseLong(arg, 16));
            println("@@ " + arg);
            for (var ref : getReferencesTo(addr)) {
                if (!ref.getReferenceType().isCall())
                    continue;
                StringBuilder sb = new StringBuilder("   " + ref.getFromAddress() + ":");
                Instruction ins = listing.getInstructionAt(ref.getFromAddress());
                for (int i = 0; i < 10 && ins != null; i++) {
                    ins = ins.getPrevious();
                    if (ins == null)
                        break;
                    if (ins.getMnemonicString().equals("bl"))
                        for (var r : ins.getReferencesFrom())
                            if (r.getReferenceType().isCall())
                                sb.append(" ").append(r.getToAddress());
                }
                println(sb.toString());
            }
        }
    }
}
