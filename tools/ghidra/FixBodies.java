// gives every sized elf function symbol its full body: FixBodies.java <file from elf_funcs.py>. clears wrongly set
// non-returning flags, disassembles each symbol's entry if it is not code yet (thumb or arm as the symbol says),
// creates missing functions and sets each body to exactly [address, address + size). prints what it could not fix.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.math.BigInteger;
import java.nio.file.*;
import java.util.*;

public class FixBodies extends GhidraScript {
    private static final Set<String> NORETURN = Set.of("abort", "exit", "_exit", "__cxa_throw", "__cxa_rethrow",
        "__cxa_pure_virtual", "__cxa_bad_cast", "__cxa_bad_typeid", "__cxa_call_unexpected", "__stack_chk_fail",
        "__assert2", "longjmp", "siglongjmp", "__gnu_cxx::__verbose_terminate_handler", "std::terminate");

    @Override
    public void run() throws Exception {
        var listing = currentProgram.getListing();
        var fm = currentProgram.getFunctionManager();
        var ctx = currentProgram.getProgramContext();
        var tmode = ctx.getRegister("TMode");
        int cleared = 0, created = 0, fixed = 0, failed = 0;
        for (Function f : fm.getFunctions(true)) {
            if (f.hasNoReturn() && !NORETURN.contains(f.getName()) && !f.getName().startsWith("__throw")
                    && !f.getName(true).contains("__throw_")) {
                f.setNoReturn(false);
                cleared++;
            }
        }
        for (String line : Files.readAllLines(Path.of(getScriptArgs()[0]))) {
            String[] p = line.trim().split("\\s+");
            if (p.length < 3) continue;
            Address a = toAddr(Long.parseLong(p[0], 16));
            long size = Long.parseLong(p[1]);
            AddressSet range = new AddressSet(a, a.add(size - 1));
            // only the entry is disassembled (with flow); disassembling every undefined byte of the range would
            // turn the literal pools into instructions and break the decompiler's constants.
            if (listing.getInstructionAt(a) == null) {
                BigInteger t = p[2].equals("T") ? BigInteger.ONE : BigInteger.ZERO;
                ctx.setValue(tmode, a, a, t);
                new DisassembleCommand(a, range, true).applyTo(currentProgram, monitor);
            }
            Function f = fm.getFunctionAt(a);
            try {
                // functions wrongly started inside this symbol's range are merged into it
                List<Address> inside = new ArrayList<>();
                for (Iterator<Function> it = fm.getFunctionsOverlapping(range); it.hasNext();) {
                    Function inner = it.next();
                    if (!inner.getEntryPoint().equals(a) && range.contains(inner.getEntryPoint()))
                        inside.add(inner.getEntryPoint());
                }
                for (Address x : inside)
                    fm.removeFunction(x);
                if (f == null) {
                    f = fm.createFunction(null, a, range, ghidra.program.model.symbol.SourceType.ANALYSIS);
                    created++;
                } else if (!f.getBody().equals(range)) {
                    f.setBody(range);
                    fixed++;
                }
            } catch (Exception e) {
                failed++;
                println("failed " + a + " " + size + ": " + e.getMessage());
            }
        }
        println("noreturn cleared " + cleared + ", created " + created + ", bodies set " + fixed + ", failed " + failed);
    }
}
