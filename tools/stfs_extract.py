# extracts an STFS (LIVE/PIRS/CON) package: stfs_extract.py <package> <outdir>
import sys, os, struct, hashlib
pkg, out = sys.argv[1], sys.argv[2]
f = open(pkg, 'rb')
def rd(o, n): f.seek(o); return f.read(n)
hs = struct.unpack('>I', rd(0x340, 4))[0]
vd = rd(0x379, 0x24)
sep = vd[2]; ftcount = struct.unpack('<H', vd[3:5])[0]; ftblock = int.from_bytes(vd[5:8], 'little')
first = (hs + 0xFFF) & ~0xFFF
sex = (~sep) & 1
step0 = 0xAB if sex == 0 else 0xAC
if sex != 0:
    sys.exit('male packages (two hash table copies) not handled')
def backing(b):
    r = (((b + 0xAA) // 0xAA) << sex) + b
    if b < 0xAA: return r
    if b < 0x70E4: return r + (((b + 0x70E4) // 0x70E4) << sex)
    return (1 << sex) + r + (((b + 0x70E4) // 0x70E4) << sex)
def addr(b): return (backing(b) << 12) + first
def hash0(b):
    if b < 0xAA: n = 0
    else:
        n = (b // 0xAA) * step0 + (((b // 0x70E4) + 1) << sex)
        if b // 0x70E4: n += 1 << sex
    return (n << 12) + first + (b % 0xAA) * 0x18
def entry(b):
    e = rd(hash0(b), 0x18)
    return e[:20], int.from_bytes(e[0x15:0x18], 'big')
bad = 0
def block(b):
    global bad
    data = rd(addr(b), 0x1000)
    if hashlib.sha1(data).digest() != entry(b)[0]: bad += 1
    return data
def chain(start, count, consecutive):
    b = start
    for _ in range(count):
        yield block(b)
        b = b + 1 if consecutive else entry(b)[1]
ents = []
for blk in chain(ftblock, ftcount, False):
    for j in range(0, 0x1000, 0x40):
        e = blk[j:j+0x40]
        if e[0] == 0: ents.append(None); continue
        fl = e[0x28]
        ents.append(dict(name=e[:fl & 0x3f].decode('latin1'), dir=bool(fl & 0x80), cons=bool(fl & 0x40),
                         blocks=int.from_bytes(e[0x29:0x2c], 'little'), start=int.from_bytes(e[0x2f:0x32], 'little'),
                         parent=struct.unpack('>h', e[0x32:0x34])[0], size=struct.unpack('>I', e[0x34:0x38])[0]))
def path(i):
    e = ents[i]
    return e['name'] if e['parent'] == -1 else os.path.join(path(e['parent']), e['name'])
nfiles = total = 0
for i, e in enumerate(ents):
    if e is None: continue
    p = os.path.join(out, path(i))
    if e['dir']: os.makedirs(p, exist_ok=True); continue
    os.makedirs(os.path.dirname(p), exist_ok=True)
    left = e['size']
    with open(p, 'wb') as o:
        for data in chain(e['start'], e['blocks'], e['cons']):
            o.write(data[:min(left, 0x1000)]); left -= 0x1000
    nfiles += 1; total += e['size']
print(f'{nfiles} files, {total} bytes, {bad} blocks failed sha1')
