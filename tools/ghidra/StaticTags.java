// for 76 byte static initializers of the form "word = bytes[3]<<24 | ... | bytes[0]" lists the target global, the
// pointer global the bytes come from and that pointer's target: StaticTags.java infile outfile
import ghidra.app.script.GhidraScript;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;

public class StaticTags extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var listing = currentProgram.getListing();
        var mem = currentProgram.getMemory();
        try (var out = new PrintWriter(args[1])) {
            for (String line : Files.readAllLines(Path.of(args[0]))) {
                line = line.trim();
                if (line.isEmpty())
                    continue;
                var fn = listing.getFunctionAt(toAddr(Long.parseLong(line.split(" ")[0], 16)));
                if (fn == null)
                    continue;
                var sb = new StringBuilder(line.split(" ")[0]);
                String read = null, write = null;
                for (var ins : listing.getInstructions(fn.getBody(), true)) {
                    for (var ref : ins.getReferencesFrom()) {
                        if (!ref.getToAddress().isMemoryAddress() || ref.getReferenceType().isFlow())
                            continue;
                        if (ref.getReferenceType().isWrite())
                            write = ref.getToAddress().toString();
                        else if (read == null)
                            read = ref.getToAddress().toString();
                    }
                }
                sb.append(' ').append(write).append(' ').append(read);
                if (read != null) {
                    try {
                        long p = mem.getInt(toAddr(Long.parseLong(read, 16))) & 0xffffffffL;
                        sb.append(' ').append(Long.toHexString(p));
                        var d = listing.getDataAt(toAddr(p));
                        if (d != null && d.hasStringValue())
                            sb.append(" \"").append(d.getValue()).append('"');
                    } catch (Exception e) {
                        sb.append(" ?");
                    }
                }
                out.println(sb);
            }
        }
    }
}
