// creates functions in the code between known functions: GapFunctions.java lo hi [lo hi]...
// ghidra finds no function that only a register load points at, such as the constructor of a native class.
// each piece starts after the padding and runs to where its flow ends. run with GHIDRA_WRITE=1.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;

public class GapFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        int created = 0, failed = 0;
        long bytes = 0;
        for (int i = 0; i + 1 < args.length; i += 2) {
            long at = Long.parseLong(args[i], 16);
            long hi = Long.parseLong(args[i + 1], 16);
            while (at < hi) {
                var addr = toAddr(at);
                var known = getFunctionContaining(addr);
                if (known != null) {
                    at = Math.max(at + 4, known.getBody().getMaxAddress().getOffset() + 1);
                    continue;
                }
                if (getInt(addr) == 0) {
                    at += 4;
                    continue;
                }
                if (getInstructionAt(addr) == null)
                    new DisassembleCommand(addr, null, true).applyTo(currentProgram, monitor);
                var made = getInstructionAt(addr) == null ? null : createFunction(addr, null);
                if (made == null) {
                    failed++;
                    println("failed " + addr);
                    at += 4;
                    continue;
                }
                created++;
                bytes += made.getBody().getNumAddresses();
                at = Math.max(at + 4, made.getBody().getMaxAddress().getOffset() + 1);
            }
        }
        println("created " + created + " functions, " + bytes + " bytes, failed " + failed);
    }
}
