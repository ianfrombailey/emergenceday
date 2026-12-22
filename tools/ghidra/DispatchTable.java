// dumps the actor dispatch registrations called from the given module functions: DispatchTable.java out addr...
// each line: module, registration function, size, the data addresses it references in order, then the handler and
// what the handler branches to.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.symbol.FlowType;
import java.io.PrintWriter;
import java.util.LinkedHashSet;

public class DispatchTable extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var listing = currentProgram.getListing();
        var getter = toAddr(0x822abcf8L);
        try (var out = new PrintWriter(args[0])) {
            for (int i = 1; i < args.length; i++) {
                var module = listing.getFunctionAt(toAddr(Long.parseLong(args[i], 16)));
                for (var ins : listing.getInstructions(module.getBody(), true)) {
                    if (!ins.getFlowType().isCall())
                        continue;
                    var flows = ins.getFlows();
                    if (flows.length != 1 || flows[0].equals(getter))
                        continue;
                    var fn = listing.getFunctionAt(flows[0]);
                    var sb = new StringBuilder();
                    sb.append(module.getEntryPoint()).append(' ').append(flows[0]).append(' ');
                    sb.append(fn == null ? -1 : fn.getBody().getNumAddresses());
                    var refs = new LinkedHashSet<String>();
                    String handler = null;
                    if (fn != null) {
                        for (var f : listing.getInstructions(fn.getBody(), true)) {
                            if (f.getFlowType().isCall())
                                sb.append(" CALL");
                            for (var ref : f.getReferencesFrom()) {
                                var to = ref.getToAddress();
                                if (!to.isMemoryAddress() || ref.getReferenceType().isFlow())
                                    continue;
                                if (listing.getInstructionAt(to) != null)
                                    handler = to.toString();
                                else
                                    refs.add(to.toString());
                            }
                        }
                    }
                    for (var r : refs)
                        sb.append(' ').append(r);
                    sb.append(" H ").append(handler);
                    if (handler != null) {
                        var h = listing.getInstructionAt(toAddr(Long.parseLong(handler, 16)));
                        sb.append(' ').append(h.getMnemonicString());
                        var hf = h.getFlows();
                        if (h.getFlowType() == FlowType.UNCONDITIONAL_JUMP && hf.length == 1)
                            sb.append(' ').append(hf[0]);
                        else
                            sb.append(" ?").append(h.toString().replace(' ', '_'));
                    }
                    out.println(sb);
                }
            }
        }
    }
}
