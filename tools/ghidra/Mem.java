// prints memory at each argument "<addr>[:<words>]": the string there if it is text, else the words with the
// name of anything they point at.
import ghidra.app.script.GhidraScript;

public class Mem extends GhidraScript {
    @Override
    public void run() throws Exception {
        for (String arg : getScriptArgs()) {
            String[] parts = arg.split(":");
            var addr = toAddr(Long.parseLong(parts[0], 16));
            int words = parts.length > 1 ? Integer.parseInt(parts[1]) : 1;
            String s = text(addr);
            if (s != null && parts.length == 1) {
                println(addr + "  \"" + s + "\"");
                continue;
            }
            for (int i = 0; i < words; i++) {
                var a = addr.add(i * 4L);
                long w = getInt(a) & 0xffffffffL;
                String note = "";
                var to = toAddr(w);
                if (currentProgram.getMemory().contains(to)) {
                    var fn = getFunctionAt(to);
                    var sym = getSymbolAt(to);
                    String t = text(to);
                    note = fn != null ? fn.getName(true) : t != null ? "\"" + t + "\"" : sym != null ? sym.getName(true) : "";
                } else if (w >= 0x3c000000L && w < 0x48000000L || w >= 0xbc000000L && w < 0xc8000000L) {
                    note = "float " + Float.intBitsToFloat((int) w);
                }
                println(String.format("%s  %08x  %s", a, w, note));
            }
        }
    }

    private String text(ghidra.program.model.address.Address a) {
        StringBuilder sb = new StringBuilder();
        try {
            for (int i = 0; i < 300; i++) {
                byte b = getByte(a.add(i));
                if (b == 0) break;
                if ((b < 0x20 || b > 0x7e) && b != 9 && b != 10 && b != 13) return null;
                sb.append((char) b);
            }
        } catch (Exception e) {
            return null;
        }
        return sb.length() >= 2 ? sb.toString() : null;
    }
}
