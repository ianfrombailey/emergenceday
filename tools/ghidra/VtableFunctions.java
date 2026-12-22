// creates functions at the targets of vtable slots that have none (small leaves like "li r3,0; blr" that nothing
// calls directly). a slot is any word in the data sections that points into .text, outside every existing
// function, and sits in a run of at least two such words. run with GHIDRA_WRITE=1.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.mem.MemoryBlock;
import java.util.ArrayList;
import java.util.List;
import java.util.TreeSet;

public class VtableFunctions extends GhidraScript {
    private MemoryBlock text;

    private boolean isCode(long value) {
        return value >= text.getStart().getOffset() && value < text.getEnd().getOffset() && (value & 3) == 0;
    }

    @Override
    public void run() throws Exception {
        text = currentProgram.getMemory().getBlock(".text");
        TreeSet<Long> targets = new TreeSet<>();
        for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
            if (block.isExecute() || !block.isInitialized()) continue;
            if (block.getName().equals(".pdata")) continue;
            List<Long> run = new ArrayList<>();
            for (long off = 0; off + 4 <= block.getSize(); off += 4) {
                long value = getInt(block.getStart().add(off)) & 0xffffffffL;
                if (isCode(value)) {
                    run.add(value);
                    continue;
                }
                if (run.size() >= 2) targets.addAll(run);
                run.clear();
            }
            if (run.size() >= 2) targets.addAll(run);
        }

        int created = 0;
        int skipped = 0;
        for (long value : targets) {
            Address addr = toAddr(value);
            if (getFunctionContaining(addr) != null) continue;
            if (getInstructionAt(addr) == null) {
                if (getDataAt(addr) != null && getDataAt(addr).isDefined()) {
                    skipped++;
                    continue;
                }
                new DisassembleCommand(addr, new AddressSet(addr, text.getEnd()), true).applyTo(currentProgram, monitor);
                if (getInstructionAt(addr) == null) {
                    skipped++;
                    continue;
                }
            }
            if (new CreateFunctionCmd(addr).applyTo(currentProgram, monitor)) created++;
            else skipped++;
        }
        println("vtable targets " + targets.size() + ", functions created " + created + ", skipped " + skipped);
    }
}
