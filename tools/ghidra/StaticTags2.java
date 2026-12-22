// for each "word = packed bytes" static initializer in a file, prints the function, the global it writes, the
// pointer it reads and the string that pointer points at: StaticTags2.java infile outfile
import ghidra.app.script.GhidraScript;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;

public class StaticTags2 extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var listing = currentProgram.getListing();
        var mem = currentProgram.getMemory();
        try (var out = new PrintWriter(args[1])) {
            for (String line : Files.readAllLines(Path.of(args[0]))) {
                String a = line.trim().split(" ")[0];
                if (a.isEmpty())
                    continue;
                var fn = listing.getFunctionAt(toAddr(Long.parseLong(a, 16)));
                if (fn == null)
                    continue;
                String read = null, write = null;
                int loads = 0;
                for (var ins : listing.getInstructions(fn.getBody(), true)) {
                    if (ins.getMnemonicString().startsWith("lbz"))
                        loads++;
                    for (var ref : ins.getReferencesFrom()) {
                        if (!ref.getToAddress().isMemoryAddress() || ref.getReferenceType().isFlow())
                            continue;
                        if (ref.getReferenceType().isWrite())
                            write = ref.getToAddress().toString();
                        else if (read == null)
                            read = ref.getToAddress().toString();
                    }
                }
                String text = "";
                if (read != null) {
                    long p = mem.getInt(toAddr(Long.parseLong(read, 16))) & 0xffffffffL;
                    byte[] b = new byte[4];
                    try {
                        mem.getBytes(toAddr(p), b);
                        text = new String(b, "ISO-8859-1").replaceAll("[^ -~]", "?");
                    } catch (Exception e) {
                        text = "?";
                    }
                }
                out.println(a + " " + write + " " + read + " lbz=" + loads + " " + text);
            }
        }
    }
}
