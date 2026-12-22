// lists the unreal classes registered through the UClass constructor: UnrealClasses.java out ctor
// follows the constants set before each call of the constructor. each line, tab separated: the class getter, size,
// class flags, name (without the A or U prefix), package, config name, constructor. unknown values are "?".
import ghidra.app.script.GhidraScript;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.scalar.Scalar;
import java.io.PrintWriter;
import java.util.HashMap;
import java.util.TreeSet;

public class UnrealClasses extends GhidraScript {
    private String wide(Long va) {
        if (va == null)
            return "?";
        var s = new StringBuilder();
        try {
            for (int i = 0; i < 128; i++) {
                int c = getShort(toAddr(va + 2 * i)) & 0xffff;
                if (c == 0)
                    return s.toString();
                if (c < 0x20 || c > 0x7e)
                    return "?";
                s.append((char) c);
            }
        } catch (Exception e) {
        }
        return "?";
    }

    private static String hex(Long v) {
        return v == null ? "?" : String.format("%x", v & 0xffffffffL);
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        var target = toAddr(Long.parseLong(args[1], 16));
        var listing = currentProgram.getListing();
        var sites = new TreeSet<ghidra.program.model.address.Address>();
        for (var ref : getReferencesTo(target))
            if (ref.getReferenceType().isCall())
                sites.add(ref.getFromAddress());
        int count = 0;
        try (var out = new PrintWriter(args[0])) {
            for (var site : sites) {
                Function fn = getFunctionContaining(site);
                if (fn == null)
                    continue;
                var regs = new HashMap<String, Long>();
                var stack = new HashMap<Long, Long>();
                for (Instruction i : listing.getInstructions(fn.getEntryPoint(), true)) {
                    if (i.getAddress().compareTo(site) >= 0)
                        break;
                    String m = i.getMnemonicString();
                    Object[] d = i.getOpObjects(0);
                    if (d.length == 0 || !(d[0] instanceof Register))
                        continue;
                    String rd = d[0].toString();
                    if (m.equals("stw")) {
                        Object[] o = i.getOpObjects(1);
                        if (o.length == 2 && o[0] instanceof Scalar && o[1].toString().equals("r1"))
                            stack.put(((Scalar) o[0]).getSignedValue(), regs.get(rd));
                        continue;
                    }
                    if (m.startsWith("st") || m.startsWith("cmp") || m.startsWith("mt"))
                        continue;
                    Long v = null;
                    int n = i.getNumOperands();
                    Object[] a = n > 1 ? i.getOpObjects(1) : new Object[0];
                    Object[] b = n > 2 ? i.getOpObjects(2) : new Object[0];
                    Long ra = a.length == 1 && a[0] instanceof Register ? regs.get(a[0].toString()) : null;
                    Long im = b.length == 1 && b[0] instanceof Scalar ? ((Scalar) b[0]).getSignedValue() : null;
                    if (m.equals("li") && a[0] instanceof Scalar)
                        v = ((Scalar) a[0]).getSignedValue();
                    else if (m.equals("lis") && a[0] instanceof Scalar)
                        v = ((Scalar) a[0]).getSignedValue() << 16;
                    else if (m.equals("addi") && ra != null && im != null)
                        v = ra + im;
                    else if (m.equals("subi") && ra != null && im != null)
                        v = ra - im;
                    else if (m.equals("ori") && ra != null && im != null)
                        v = ra | (im & 0xffff);
                    else if ((m.equals("or") || m.equals("mr")) && ra != null && (n == 2 || a[0].equals(b[0])))
                        v = ra;
                    regs.put(rd, v);
                    if (m.equals("bl"))
                        regs.clear();
                }
                out.println(fn.getEntryPoint() + "\t" + hex(regs.get("r5")) + "\t" + hex(regs.get("r6")) + "\t"
                    + wide(regs.get("r8")) + "\t" + wide(regs.get("r9")) + "\t" + wide(regs.get("r10")) + "\t"
                    + hex(stack.get(0x5cL)));
                count++;
            }
        }
        println("classes " + count);
    }
}
