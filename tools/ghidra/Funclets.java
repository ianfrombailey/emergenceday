// lists the exception unwind funclets: functions nothing calls that read r12 (the parent's frame) before writing
// it. each line is the funclet and the function just before it, its parent: Funclets.java outfile
import ghidra.app.script.GhidraScript;
import ghidra.program.model.lang.Register;
import java.io.PrintWriter;

public class Funclets extends GhidraScript {
    @Override
    public void run() throws Exception {
        var listing = currentProgram.getListing();
        Register r12 = currentProgram.getRegister("r12");
        try (var out = new PrintWriter(getScriptArgs()[0])) {
            ghidra.program.model.listing.Function prev = null;
            for (var fn : listing.getFunctions(true)) {
                boolean called = false;
                for (var ref : getReferencesTo(fn.getEntryPoint())) {
                    if (ref.getReferenceType().isCall()) {
                        called = true;
                        break;
                    }
                }
                boolean funclet = false;
                if (!called) {
                    int n = 0;
                    for (var ins : listing.getInstructions(fn.getBody(), true)) {
                        if (n++ > 8)
                            break;
                        boolean reads = false;
                        for (Object o : ins.getInputObjects())
                            if (r12.equals(o))
                                reads = true;
                        boolean writes = false;
                        for (Object o : ins.getResultObjects())
                            if (r12.equals(o))
                                writes = true;
                        if (ins.getMnemonicString().equals("mfspr"))
                            break;
                        if (reads) {
                            funclet = true;
                            break;
                        }
                        if (writes)
                            break;
                    }
                }
                if (funclet && prev != null)
                    out.println(fn.getEntryPoint() + " " + prev.getEntryPoint() + " " + fn.getBody().getNumAddresses());
                if (!funclet)
                    prev = fn;
            }
        }
    }
}
