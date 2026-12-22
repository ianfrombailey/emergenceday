// finds the unreal native export table: {name string, function} pairs in the data blocks, where the name is
// IMPLEMENT_FUNCTION's "int<Class>exec<Func>". prints "<entry addr>\t<function addr>\t<Class>::exec<Func>" per entry.
// UnrealNatives.java [out file]
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import java.io.PrintWriter;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class UnrealNatives extends GhidraScript {
    private static final Pattern NAME = Pattern.compile("int([A-Za-z_]\\w*?)exec(\\w+)");
    private Memory mem;

    private MemoryBlock blockAt(long va) {
        try {
            return mem.getBlock(toAddr(va));
        } catch (Exception e) {
            return null;
        }
    }

    private String cstr(long va) {
        MemoryBlock b = blockAt(va);
        if (b == null || !b.isInitialized() || b.isExecute()) {
            return null;
        }
        try {
            Address a = toAddr(va);
            StringBuilder s = new StringBuilder();
            // the names are 8 bit or big endian 16 bit text
            boolean wide = mem.getByte(a) == 0;
            for (int i = 0; i < 256; i++) {
                int c = wide ? mem.getShort(a.add(2 * i)) & 0xffff : mem.getByte(a.add(i)) & 0xff;
                if (c == 0) {
                    return s.toString();
                }
                if (c < 0x20 || c > 0x7e) {
                    return null;
                }
                s.append((char) c);
            }
        } catch (Exception e) {
        }
        return null;
    }

    @Override
    public void run() throws Exception {
        mem = currentProgram.getMemory();
        String[] args = getScriptArgs();
        PrintWriter out = args.length > 0 ? new PrintWriter(args[0]) : null;
        int total = 0;
        for (MemoryBlock b : mem.getBlocks()) {
            if (b.isExecute() || !b.isInitialized() || b.getName().equals(".reloc") || b.getName().equals(".pdata")) {
                continue;
            }
            long start = b.getStart().getOffset(), end = start + b.getSize() - 8;
            for (long va = start; va <= end; va += 4) {
                Address a = toAddr(va);
                long fn = mem.getInt(a.add(4)) & 0xffffffffL;
                MemoryBlock fb = blockAt(fn);
                if (fb == null || !fb.isExecute()) {
                    continue;
                }
                String name = cstr(mem.getInt(a) & 0xffffffffL);
                if (name == null) {
                    continue;
                }
                Matcher m = NAME.matcher(name);
                if (!m.matches()) {
                    continue;
                }
                String line = String.format("%08x\t%08x\t%s::exec%s", va, fn, m.group(1), m.group(2));
                if (out != null) {
                    out.println(line);
                } else {
                    println(line);
                }
                total++;
            }
        }
        if (out != null) {
            out.close();
        }
        println("native entries " + total);
    }
}
