// lists the exception handling actions of every function with a FuncInfo: the unwind map's actions and the try
// blocks' catch handlers. the two words before such a function are the frame handler and its FuncInfo.
// each line: the action, its parent function and the action's size: EhActions.java outfile
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import java.io.PrintWriter;
import java.util.TreeSet;

public class EhActions extends GhidraScript {
    private long word(Address a) throws Exception {
        return getInt(a) & 0xffffffffL;
    }

    @Override
    public void run() throws Exception {
        var listing = currentProgram.getListing();
        var space = currentProgram.getAddressFactory().getDefaultAddressSpace();
        try (var out = new PrintWriter(getScriptArgs()[0])) {
            for (var fn : listing.getFunctions(true)) {
                Address entry = fn.getEntryPoint();
                long info;
                try {
                    info = word(entry.subtract(4));
                } catch (Exception e) {
                    continue;
                }
                Address infoAddr = space.getAddress(info);
                long magic;
                try {
                    magic = word(infoAddr);
                } catch (Exception e) {
                    continue;
                }
                if (magic != 0x19930522L)
                    continue;
                var actions = new TreeSet<Long>();
                long states = word(infoAddr.add(4));
                long map = word(infoAddr.add(8));
                for (long i = 0; i < states && i < 4096; i++) {
                    long action = word(space.getAddress(map + i * 8 + 4));
                    if (action != 0)
                        actions.add(action);
                }
                long tries = word(infoAddr.add(12));
                long tryMap = word(infoAddr.add(16));
                for (long i = 0; i < tries && i < 256; i++) {
                    Address block = space.getAddress(tryMap + i * 20);
                    long catches = word(block.add(12));
                    long catchMap = word(block.add(16));
                    for (long j = 0; j < catches && j < 64; j++) {
                        long handler = word(space.getAddress(catchMap + j * 16 + 12));
                        if (handler != 0)
                            actions.add(handler);
                    }
                }
                for (long action : actions) {
                    var target = listing.getFunctionAt(space.getAddress(action));
                    long size = target == null ? 0 : target.getBody().getNumAddresses();
                    out.println(String.format("%08x %s %d", action, entry, size));
                }
            }
        }
    }
}
