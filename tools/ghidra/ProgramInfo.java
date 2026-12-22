// prints the program's language, image base, memory blocks and the program information the loader stored.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Program;

public class ProgramInfo extends GhidraScript {
    @Override
    public void run() throws Exception {
        println("language " + currentProgram.getLanguageID() + " " + currentProgram.getCompilerSpec().getCompilerSpecID());
        println("image base " + currentProgram.getImageBase());
        for (var b : currentProgram.getMemory().getBlocks()) {
            String perms = (b.isRead() ? "r" : "-") + (b.isWrite() ? "w" : "-") + (b.isExecute() ? "x" : "-");
            println(String.format("block %-10s %s %08x %s %s", b.getName(), b.getStart(), b.getSize(), perms,
                b.isInitialized() ? "init" : "uninit"));
        }
        var opts = currentProgram.getOptions(Program.PROGRAM_INFO);
        for (var name : opts.getOptionNames()) {
            println("info " + name + " = " + opts.getValueAsString(name));
        }
    }
}
