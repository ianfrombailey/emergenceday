// analysis options for the first import. the non-returning discovery wrongly marks __savegprlr and friends as
// never returning, which cuts most function bodies short after their prologue.
import ghidra.app.script.GhidraScript;

public class ImportOptions extends GhidraScript {
    @Override
    public void run() throws Exception {
        setAnalysisOption(currentProgram, "Non-Returning Functions - Discovered", "false");
    }
}
