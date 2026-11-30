// pre-script for the import and later analysis passes. turns off the analyzer that guesses non-returning functions:
// on this arm code it marks ordinary functions (BlHash) as non-returning and every caller's body ends at the call.
// turns on the arm aggressive instruction finder, which picks up the arm-mode c++ runtime and libgcc code that
// nothing calls directly and that has no symbols.
import ghidra.app.script.GhidraScript;

public class ImportOptions extends GhidraScript {
    @Override
    public void run() throws Exception {
        setAnalysisOption(currentProgram, "Non-Returning Functions - Discovered", "false");
        setAnalysisOption(currentProgram, "ARM Aggressive Instruction Finder", "true");
    }
}
