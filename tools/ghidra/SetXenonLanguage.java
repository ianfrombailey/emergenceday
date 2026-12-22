// moves the program to the Xenon language (tools/ghidra/xenon/install.sh), which knows the vmx128 instructions,
// then disassembles everywhere the old language stopped at one and fixes the function bodies. run with GHIDRA_WRITE=1.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.database.ProgramDB;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.CompilerSpecID;
import ghidra.program.model.lang.LanguageID;
import ghidra.program.model.listing.Bookmark;
import ghidra.program.model.listing.BookmarkType;
import ghidra.program.model.listing.Function;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.util.DefaultLanguageService;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

public class SetXenonLanguage extends GhidraScript {
    @Override
    public void run() throws Exception {
        LanguageID xenon = new LanguageID("PowerPC:BE:64:Xenon-32addr");
        if (!currentProgram.getLanguageID().equals(xenon)) {
            var language = DefaultLanguageService.getLanguageService().getLanguage(xenon);
            ((ProgramDB) currentProgram).setLanguage(language, new CompilerSpecID("default"), true, monitor);
            println("language set to " + xenon);
        }

        List<Address> bad = new ArrayList<>();
        Iterator<Bookmark> it = currentProgram.getBookmarkManager().getBookmarksIterator(BookmarkType.ERROR);
        while (it.hasNext()) {
            Bookmark mark = it.next();
            if (mark.getCategory().equals("Bad Instruction")) bad.add(mark.getAddress());
        }
        int fixed = 0;
        for (Address addr : bad) {
            currentProgram.getBookmarkManager().removeBookmarks(new ghidra.program.model.address.AddressSet(addr), BookmarkType.ERROR, "Bad Instruction", monitor);
            if (getInstructionAt(addr) == null) {
                new DisassembleCommand(addr, null, true).applyTo(currentProgram, monitor);
                if (getInstructionAt(addr) != null) fixed++;
            }
        }
        println("bad instruction marks " + bad.size() + ", now disassembled " + fixed);

        // .pdata gives every function's length in instructions (bits 8-29 of the second word)
        MemoryBlock pdata = currentProgram.getMemory().getBlock(".pdata");
        int gaps = 0;
        for (long off = 0; off + 8 <= pdata.getSize(); off += 8) {
            long start = getInt(pdata.getStart().add(off)) & 0xffffffffL;
            long length = ((getInt(pdata.getStart().add(off + 4)) >>> 8) & 0x3fffff) * 4L;
            if (start == 0 || length == 0) continue;
            Address end = toAddr(start + length);
            for (Address addr = toAddr(start); addr.compareTo(end) < 0; addr = addr.add(4)) {
                if (getInstructionAt(addr) != null || getDataAt(addr) != null && getDataAt(addr).isDefined()) continue;
                if (currentProgram.getListing().getInstructionContaining(addr) != null) continue;
                new DisassembleCommand(addr, null, true).applyTo(currentProgram, monitor);
                if (getInstructionAt(addr) != null) gaps++;
            }
        }
        println("disassembled " + gaps + " gaps inside .pdata functions");

        int bodies = 0;
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            long before = f.getBody().getNumAddresses();
            CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor);
            if (f.getBody().getNumAddresses() != before) bodies++;
        }
        int left = 0;
        it = currentProgram.getBookmarkManager().getBookmarksIterator(BookmarkType.ERROR);
        while (it.hasNext()) if (it.next().getCategory().equals("Bad Instruction")) left++;
        println("function bodies changed " + bodies + ", bad instruction marks left " + left);
    }
}
