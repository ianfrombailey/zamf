// writes every defined string to a file, one per line as "addr<tab>text" with \n, \r, \t and \\ escaped: AllStrings.java out
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Data;
import java.io.*;

public class AllStrings extends GhidraScript {
    @Override
    public void run() throws Exception {
        try (PrintWriter w = new PrintWriter(new BufferedWriter(new FileWriter(getScriptArgs()[0])))) {
            for (Data d : currentProgram.getListing().getDefinedData(true)) {
                if (!(d.getValue() instanceof String s))
                    continue;
                w.println(d.getAddress() + "\t" + s.replace("\\", "\\\\").replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t"));
            }
        }
    }
}
