// creates a function at every .pdata entry that has none. ghidra's analysis misses several thousand of them.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.mem.MemoryBlock;

public class PdataFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        MemoryBlock pdata = currentProgram.getMemory().getBlock(".pdata");
        int created = 0, failed = 0;
        for (long off = 0; off + 8 <= pdata.getSize(); off += 8) {
            long start = getInt(pdata.getStart().add(off)) & 0xffffffffL;
            if (start == 0) continue;
            var addr = toAddr(start);
            if (getFunctionAt(addr) != null) continue;
            var inside = getFunctionContaining(addr);
            if (inside != null) removeFunction(inside);
            if (getInstructionAt(addr) == null) new DisassembleCommand(addr, null, true).applyTo(currentProgram, monitor);
            if (createFunction(addr, null) != null) created++;
            else failed++;
            if (inside != null && getFunctionAt(inside.getEntryPoint()) == null) createFunction(inside.getEntryPoint(), null);
        }
        println("created " + created + ", failed " + failed + ", total " + currentProgram.getFunctionManager().getFunctionCount());
    }
}
