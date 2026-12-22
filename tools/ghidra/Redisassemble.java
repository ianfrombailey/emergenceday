// after the xenon language changes (tools/ghidra/xenon/install.sh), parses every instruction inside the .pdata
// function ranges again, redoes the ones that now decode differently, disassembles the gaps and fixes the function
// bodies. run with GHIDRA_WRITE=1.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.PseudoInstruction;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.lang.InstructionPrototype;
import ghidra.program.model.listing.BookmarkType;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.mem.MemoryBufferImpl;
import ghidra.program.model.lang.ProcessorContextImpl;
import java.util.ArrayList;
import java.util.List;

public class Redisassemble extends GhidraScript {
    private boolean parses(Address addr) {
        try {
            var language = currentProgram.getLanguage();
            language.parse(new MemoryBufferImpl(currentProgram.getMemory(), addr), new ProcessorContextImpl(language), false);
            return true;
        } catch (Exception e) {
            return false;
        }
    }

    @Override
    public void run() throws Exception {
        var language = currentProgram.getLanguage();
        var listing = currentProgram.getListing();
        MemoryBlock pdata = currentProgram.getMemory().getBlock(".pdata");
        List<long[]> ranges = new ArrayList<>();
        for (long off = 0; off + 8 <= pdata.getSize(); off += 8) {
            long start = getInt(pdata.getStart().add(off)) & 0xffffffffL;
            long length = ((getInt(pdata.getStart().add(off + 4)) >>> 8) & 0x3fffff) * 4L;
            if (start != 0 && length != 0) ranges.add(new long[] {start, length});
        }

        int changed = 0;
        AddressSet redo = new AddressSet();
        for (long[] r : ranges) {
            Address end = toAddr(r[0] + r[1]);
            for (Address addr = toAddr(r[0]); addr.compareTo(end) < 0; addr = addr.add(4)) {
                Instruction insn = getInstructionAt(addr);
                if (insn == null) continue;
                String fresh;
                try {
                    var buf = new MemoryBufferImpl(currentProgram.getMemory(), addr);
                    var ctx = new ProcessorContextImpl(language);
                    InstructionPrototype proto = language.parse(buf, ctx, false);
                    fresh = new PseudoInstruction(currentProgram, addr, proto, buf, ctx).getMnemonicString();
                } catch (Exception e) {
                    fresh = null;
                }
                if (fresh == null || !fresh.equals(insn.getMnemonicString())) {
                    redo.add(addr, addr.add(3));
                    changed++;
                }
            }
        }
        for (var range : redo) listing.clearCodeUnits(range.getMinAddress(), range.getMaxAddress(), false);
        println("instructions that decode differently now: " + changed);

        int gaps = 0;
        for (long[] r : ranges) {
            Address end = toAddr(r[0] + r[1]);
            for (Address addr = toAddr(r[0]); addr.compareTo(end) < 0; addr = addr.add(4)) {
                if (getInstructionAt(addr) != null) continue;
                if (getDataAt(addr) != null && getDataAt(addr).isDefined()) continue;
                if (listing.getInstructionContaining(addr) != null) continue;
                currentProgram.getBookmarkManager().removeBookmarks(new AddressSet(addr), BookmarkType.ERROR, "Bad Instruction", monitor);
                new DisassembleCommand(addr, new AddressSet(addr, end.subtract(1)), true).applyTo(currentProgram, monitor);
                if (getInstructionAt(addr) != null) gaps++;
            }
        }
        println("disassembled " + gaps + " gaps inside .pdata functions");

        // .pdata has the exact extent of every function, so it replaces whatever flow analysis found
        int bodies = 0;
        for (long[] r : ranges) {
            Function f = getFunctionAt(toAddr(r[0]));
            if (f == null) continue;
            AddressSet body = new AddressSet(toAddr(r[0]), toAddr(r[0] + r[1] - 1));
            if (f.getBody().equals(body)) continue;
            try {
                f.setBody(body);
                bodies++;
            } catch (Exception e) {
                println("body of " + f.getEntryPoint() + " not set: " + e.getMessage());
            }
        }
        // functions without a .pdata entry (leaves called directly) still end where the old language stopped:
        // disassemble wherever one of their instructions flows to nothing, then let ghidra regrow the body
        int flows = 0;
        int grown = 0;
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            boolean more = true;
            while (more) {
                more = false;
                for (Instruction insn : listing.getInstructions(f.getBody(), true)) {
                    List<Address> targets = new ArrayList<>();
                    if (insn.getFallThrough() != null) targets.add(insn.getFallThrough());
                    for (Address a : insn.getFlows()) targets.add(a);
                    for (Address a : targets) {
                        if (getInstructionAt(a) != null || listing.getInstructionContaining(a) != null) continue;
                        if (getDataAt(a) != null && getDataAt(a).isDefined()) continue;
                        if (!parses(a)) continue;
                        new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
                        if (getInstructionAt(a) != null) {
                            flows++;
                            more = true;
                        }
                    }
                }
                if (more) {
                    long before = f.getBody().getNumAddresses();
                    CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor);
                    if (f.getBody().getNumAddresses() != before) grown++;
                }
            }
        }
        println("disassembled " + flows + " flow targets, function bodies grown " + grown);

        int left = 0;
        var it = currentProgram.getBookmarkManager().getBookmarksIterator(BookmarkType.ERROR);
        while (it.hasNext()) if (it.next().getCategory().equals("Bad Instruction")) left++;
        println("function bodies changed " + bodies + ", bad instruction marks left " + left);
    }
}
