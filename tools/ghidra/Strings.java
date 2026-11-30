// prints every defined string containing one of the arguments, with its address: Strings.java needle...
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Data;

public class Strings extends GhidraScript {
    @Override
    public void run() throws Exception {
        for (Data d : currentProgram.getListing().getDefinedData(true)) {
            if (!(d.getValue() instanceof String s))
                continue;
            for (String needle : getScriptArgs()) {
                if (s.contains(needle)) {
                    println(d.getAddress() + " " + s);
                    break;
                }
            }
        }
    }
}
