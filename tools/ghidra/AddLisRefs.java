// adds the data references ghidra misses on the xbox 360: lis followed by addi, ori or a load/store off the same
// register. targets that hold ascii text also get a string defined so the other scripts can show them.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.StringDataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;
import java.util.HashMap;
import java.util.Map;

public class AddLisRefs extends GhidraScript {
    private static final int[] LOADS = {32, 33, 34, 35, 40, 41, 42, 43, 46};

    @Override
    public void run() throws Exception {
        Memory mem = currentProgram.getMemory();
        MemoryBlock text = mem.getBlock(".text");
        ReferenceManager refs = currentProgram.getReferenceManager();
        int added = 0, strings = 0;
        for (Function fn : currentProgram.getFunctionManager().getFunctions(true)) {
            if (!text.contains(fn.getEntryPoint())) continue;
            Map<Integer, Long> regs = new HashMap<>();
            for (Instruction ins : currentProgram.getListing().getInstructions(fn.getBody(), true)) {
                int w = mem.getInt(ins.getAddress());
                int op = w >>> 26, d = (w >>> 21) & 31, a = (w >>> 16) & 31, imm = w & 0xffff;
                long simm = (short) imm;
                if (op == 15 && a == 0) { regs.put(d, ((long) imm << 16) & 0xffffffffL); continue; }
                if (op == 18 && (w & 1) != 0) {
                    regs.remove(0);
                    for (int r = 3; r <= 12; r++) regs.remove(r);
                    continue;
                }
                Long target = null;
                if (op == 14 && regs.containsKey(a)) {
                    target = (regs.get(a) + simm) & 0xffffffffL;
                    regs.put(d, target);
                } else if (op == 24 && regs.containsKey(d)) {
                    target = regs.get(d) | imm;
                    regs.put(a, target);
                } else if (op >= 32 && op <= 55 && regs.containsKey(a)) {
                    target = (regs.get(a) + simm) & 0xffffffffL;
                    if (isLoad(op)) regs.remove(d);
                } else {
                    if (op == 14 || op == 15 || op == 31 || isLoad(op)) regs.remove(d);
                    if (op == 21 || op == 24 || op == 25 || op == 28 || op == 29) regs.remove(a);
                }
                if (target == null) continue;
                Address to = toAddr(target);
                MemoryBlock block = mem.getBlock(to);
                if (block == null || !block.isInitialized()) continue;
                RefType type = text.contains(to) ? RefType.DATA : isStore(op) ? RefType.WRITE : RefType.READ;
                refs.addMemoryReference(ins.getAddress(), to, type, SourceType.ANALYSIS, 0);
                added++;
                if (!text.contains(to) && defineString(to)) strings++;
            }
        }
        println("references added " + added + ", strings defined " + strings);
    }

    private boolean isLoad(int op) {
        for (int l : LOADS) if (l == op) return true;
        return false;
    }

    private boolean isStore(int op) {
        return (op >= 36 && op <= 39) || op == 44 || op == 45 || op == 47 || (op >= 52 && op <= 55);
    }

    private boolean defineString(Address a) throws Exception {
        if (getDataAt(a) != null && getDataAt(a).isDefined()) return false;
        int n = 0;
        while (n < 1024) {
            byte b = getByte(a.add(n));
            if (b == 0) break;
            if ((b < 0x20 || b > 0x7e) && b != 9 && b != 10 && b != 13) return false;
            n++;
        }
        if (n < 4) return false;
        try {
            createData(a, new StringDataType());
            return true;
        } catch (Exception e) {
            return false;
        }
    }
}
