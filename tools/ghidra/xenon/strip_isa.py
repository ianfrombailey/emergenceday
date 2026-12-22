# removes the opcode 4 instructions that xenon does not have from a copied sleigh file. newer power isa vector
# instructions (vcmpequd, vcmpnezw, ...) and the isa 3.0 maddhd family share encodings with vmx128, and sleigh
# would pick them over the vmx128 loads and stores. only the original altivec set is kept.
import re
import sys

ALTIVEC = set("""
mfvscr mtvscr vaddcuw vaddfp vaddsbs vaddshs vaddsws vaddubm vaddubs vadduhm vadduhs vadduwm vadduws vand vandc
vavgsb vavgsh vavgsw vavgub vavguh vavguw vcfsx vcfux vcmpbfp vcmpeqfp vcmpequb vcmpequh vcmpequw vcmpgefp
vcmpgtfp vcmpgtsb vcmpgtsh vcmpgtsw vcmpgtub vcmpgtuh vcmpgtuw vctsxs vctuxs vexptefp vlogefp vmaddfp vmaxfp
vmaxsb vmaxsh vmaxsw vmaxub vmaxuh vmaxuw vmhaddshs vmhraddshs vminfp vminsb vminsh vminsw vminub vminuh vminuw
vmladduhm vmrghb vmrghh vmrghw vmrglb vmrglh vmrglw vmsummbm vmsumshm vmsumshs vmsumubm vmsumuhm vmsumuhs vmulesb
vmulesh vmuleub vmuleuh vmulosb vmulosh vmuloub vmulouh vnmsubfp vnor vor vperm vpkpx vpkshss vpkshus vpkswss
vpkswus vpkuhum vpkuhus vpkuwum vpkuwus vrefp vrfim vrfin vrfip vrfiz vrlb vrlh vrlw vrsqrtefp vsel vsl vslb
vsldoi vslh vslo vslw vspltb vsplth vspltisb vspltish vspltisw vspltw vsr vsrab vsrah vsraw vsrb vsrh vsro vsrw
vsubcuw vsubfp vsubsbs vsubshs vsubsws vsububm vsububs vsubuhm vsubuhs vsubuwm vsubuws vsum2sws vsum4sbs
vsum4shs vsum4ubs vsumsws vupkhpx vupkhsb vupkhsh vupklpx vupklsb vupklsh vxor
""".split())

header = re.compile(r"^:([A-Za-z0-9_.]+)\s.*\bOP=4\b")


def strip(lines):
    out = []
    i = 0
    removed = []
    while i < len(lines):
        m = header.match(lines[i])
        if m and m.group(1).rstrip(".") not in ALTIVEC:
            removed.append(m.group(1))
            depth = 0
            seen = False
            while i < len(lines):
                depth += lines[i].count("{") - lines[i].count("}")
                seen = seen or "{" in lines[i]
                i += 1
                if seen and depth <= 0:
                    break
            continue
        out.append(lines[i])
        i += 1
    return out, removed


for path in sys.argv[1:]:
    with open(path) as f:
        lines = f.readlines()
    lines, removed = strip(lines)
    with open(path, "w") as f:
        f.writelines(lines)
    print(f"{path}: removed {len(removed)} constructors")
