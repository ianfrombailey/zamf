// creates functions at given addresses that nothing reaches: GapFunctions.java <file of "<hex address> A|T">.
// each address is disassembled in arm (A) or thumb (T) mode and a function is created there if none exists.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import java.math.BigInteger;
import java.nio.file.*;

public class GapFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        var ctx = currentProgram.getProgramContext();
        var tmode = ctx.getRegister("TMode");
        var listing = currentProgram.getListing();
        int made = 0, skipped = 0;
        for (String line : Files.readAllLines(Path.of(getScriptArgs()[0]))) {
            String[] p = line.trim().split("\\s+");
            if (p.length < 2) continue;
            Address a = toAddr(Long.parseLong(p[0], 16));
            if (currentProgram.getFunctionManager().getFunctionContaining(a) != null) {
                skipped++;
                continue;
            }
            if (listing.getInstructionAt(a) == null) {
                ctx.setValue(tmode, a, a, p[1].equals("T") ? BigInteger.ONE : BigInteger.ZERO);
                new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
            }
            if (listing.getInstructionAt(a) != null && new CreateFunctionCmd(a).applyTo(currentProgram, monitor))
                made++;
            else
                skipped++;
        }
        println("gap functions made " + made + ", skipped " + skipped);
    }
}
