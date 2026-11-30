// dumps every function in [lo, hi) as one line: Shapes.java out lo hi
// each line: address, size, a hash of the instruction shape (mnemonics and registers, with constants and addresses
// left out), then the constants and referenced addresses in order. functions with the same hash differ only there.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import java.io.PrintWriter;

public class Shapes extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var listing = currentProgram.getListing();
        var lo = toAddr(Long.parseLong(args[1], 16));
        var hi = toAddr(Long.parseLong(args[2], 16));
        try (var out = new PrintWriter(args[0])) {
            for (var fn : listing.getFunctions(lo, true)) {
                if (fn.getEntryPoint().compareTo(hi) >= 0)
                    break;
                var shape = new StringBuilder();
                var vals = new StringBuilder();
                for (var ins : listing.getInstructions(fn.getBody(), true)) {
                    shape.append(ins.getMnemonicString());
                    for (int i = 0; i < ins.getNumOperands(); i++) {
                        shape.append(i == 0 ? ' ' : ',');
                        for (var o : ins.getOpObjects(i)) {
                            if (o instanceof Register r)
                                shape.append(r.getName());
                            else if (o instanceof Scalar s) {
                                shape.append('#');
                                vals.append(' ').append(Long.toHexString(s.getUnsignedValue()));
                            } else if (o instanceof Address a) {
                                shape.append('@');
                                // branches inside the function keep their offset so loops stay part of the shape
                                if (fn.getBody().contains(a))
                                    shape.append(a.subtract(fn.getEntryPoint()));
                                else
                                    vals.append(' ').append(a);
                            }
                        }
                    }
                    shape.append(';');
                }
                out.println(fn.getEntryPoint() + " " + fn.getBody().getNumAddresses() + " "
                    + Integer.toHexString(shape.toString().hashCode()) + vals);
            }
        }
    }
}
