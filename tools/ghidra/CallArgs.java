// prints the calls of each function with the constant arguments known at each call: CallArgs.java out addr...
// a linear scan that follows lis/addi/ori/li/mr into registers (no branches). each line: function, then
// "C target r3 r4 r5 r6" per call and "S offset(base) value" per store of a known value. unknown values are "?".
import ghidra.app.script.GhidraScript;
import ghidra.program.model.lang.Register;
import ghidra.program.model.scalar.Scalar;
import java.io.PrintWriter;
import java.util.HashMap;

public class CallArgs extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var listing = currentProgram.getListing();
        try (var out = new PrintWriter(args[0])) {
            for (int a = 1; a < args.length; a++) {
                var fn = listing.getFunctionAt(toAddr(Long.parseLong(args[a], 16)));
                if (fn == null)
                    continue;
                var regs = new HashMap<String, Long>();
                var sb = new StringBuilder(fn.getEntryPoint().toString());
                for (var ins : listing.getInstructions(fn.getBody(), true)) {
                    String m = ins.getMnemonicString();
                    int n = ins.getNumOperands();
                    String d = n > 0 && ins.getOpObjects(0).length == 1 && ins.getOpObjects(0)[0] instanceof Register r ? r.getName() : null;
                    Long imm = null;
                    for (int i = 1; i < n; i++)
                        for (var o : ins.getOpObjects(i))
                            if (o instanceof Scalar s)
                                imm = s.getSignedValue();
                    String src = n > 1 && ins.getOpObjects(1).length > 0 && ins.getOpObjects(1)[0] instanceof Register r ? r.getName() : null;
                    if (m.equals("lis") && d != null && imm != null) {
                        regs.put(d, (imm << 16) & 0xffffffffL);
                    } else if ((m.equals("addi") || m.equals("subi")) && d != null && imm != null && src != null && !src.equals("r1")) {
                        Long b = regs.get(src);
                        long v = m.equals("subi") ? -imm : imm;
                        if (b != null)
                            regs.put(d, (b + v) & 0xffffffffL);
                        else
                            regs.remove(d);
                    } else if (m.equals("ori") && d != null && imm != null && src != null) {
                        Long b = regs.get(src);
                        if (b != null)
                            regs.put(d, (b | imm) & 0xffffffffL);
                        else
                            regs.remove(d);
                    } else if (m.equals("li") && d != null && imm != null) {
                        regs.put(d, imm & 0xffffffffL);
                    } else if ((m.equals("or") || m.equals("mr")) && d != null && src != null) {
                        Long b = regs.get(src);
                        if (b != null)
                            regs.put(d, b);
                        else
                            regs.remove(d);
                    } else if (m.startsWith("st") && n == 2) {
                        String v = ins.getOpObjects(0).length > 0 && ins.getOpObjects(0)[0] instanceof Register r ? r.getName() : null;
                        Long val = v == null ? null : regs.get(v);
                        if (val != null)
                            sb.append(" S ").append(ins.getDefaultOperandRepresentation(1)).append(' ').append(Long.toHexString(val));
                    } else if (ins.getFlowType().isCall()) {
                        var f = ins.getFlows();
                        sb.append(" C ").append(f.length > 0 ? f[0].toString() : "?");
                        for (String r : new String[] {"r3", "r4", "r5", "r6"}) {
                            Long v = regs.get(r);
                            sb.append(' ').append(v == null ? "?" : Long.toHexString(v));
                        }
                        // calls clobber the volatile registers
                        for (String r : new String[] {"r0", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12"})
                            regs.remove(r);
                    } else if (d != null) {
                        regs.remove(d);
                    }
                }
                out.println(sb);
            }
        }
    }
}
