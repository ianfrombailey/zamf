// prints raw disassembly starting at each address argument, up to the first blr (for code ghidra has no function for).
// "addr:n" prints n instructions instead, past any blr.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Instruction;

public class DisasmAt extends GhidraScript {
    @Override
    public void run() throws Exception {
        for (String arg : getScriptArgs()) {
            String[] parts = arg.split(":");
            var addr = toAddr(Long.parseLong(parts[0], 16));
            int count = parts.length > 1 ? Integer.parseInt(parts[1]) : 400;
            boolean stopAtBlr = parts.length == 1;
            println("@@ " + addr);
            for (int i = 0; i < count; i++) {
                Instruction ins = getInstructionAt(addr);
                if (ins == null) {
                    disassemble(addr);
                    ins = getInstructionAt(addr);
                    if (ins == null) break;
                }
                println(ins.getAddress() + "  " + ins);
                if (stopAtBlr && ins.getMnemonicString().equals("blr")) break;
                addr = ins.getMaxAddress().add(1);
            }
        }
    }
}
