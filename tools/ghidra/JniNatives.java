// prints the native methods the java side calls: exported Java_* symbols, and JNI_OnLoad if present, one per line
// as "<address> <name>".
import ghidra.app.script.GhidraScript;

public class JniNatives extends GhidraScript {
    @Override
    public void run() throws Exception {
        for (var f : currentProgram.getFunctionManager().getFunctions(true)) {
            String n = f.getName();
            if (n.startsWith("Java_") || n.equals("JNI_OnLoad") || n.equals("JNI_OnUnload"))
                println(f.getEntryPoint() + " " + n);
        }
    }
}
