#!/usr/bin/env python3
"""objdiff.py A.o B.o: which sections of two ELF64 relocatable objects differ, and how (sizes, first difference,
and for symbols and relocations whether the two hold the same entries in another order)."""
import struct, sys, collections

def load(path):
    d = open(path, 'rb').read()
    shoff, = struct.unpack_from('<Q', d, 0x28)
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 0x3A)
    secs = []
    for i in range(shnum):
        name, typ, flags, addr, off, size, link, info, align, entsize = struct.unpack_from('<IIQQQQIIQQ', d, shoff + i * shentsize)
        secs.append(dict(name=name, type=typ, off=off, size=size, link=link, info=info, entsize=entsize))
    strs = d[secs[shstrndx]['off']:secs[shstrndx]['off'] + secs[shstrndx]['size']]
    out = collections.OrderedDict()
    for s in secs:
        n = strs[s['name']:strs.index(b'\0', s['name'])].decode()
        s['data'] = b'' if s['type'] == 8 else d[s['off']:s['off'] + s['size']]
        out[n] = s
    return out

def symbols(o):
    sym = o['.symtab']; st = o['.strtab']['data']
    names = list(o.keys())
    res = []
    for i in range(sym['size'] // 24):
        name, info, other, shndx, value, size = struct.unpack_from('<IBBHQQ', sym['data'], i * 24)
        n = st[name:st.index(b'\0', name)].decode()
        res.append((n, info, other, names[shndx] if shndx < len(names) else shndx, value, size))
    return res

def relocs(o, name, syms):
    r = o.get(name)
    res = []
    if r is None:
        return res
    for i in range(r['size'] // 24):
        off, info, addend = struct.unpack_from('<QQq', r['data'], i * 24)
        s = syms[info >> 32]
        res.append((off, info & 0xffffffff, (s[0], s[3]) if s[0] else ('', s[3]), addend))
    return res

a, b = load(sys.argv[1]), load(sys.argv[2])
sa, sb = symbols(a), symbols(b)
for n in a:
    if n not in b:
        print(f'{n}: only in the first'); continue
    da, db = a[n]['data'], b[n]['data']
    if a[n]['type'] == 8:
        same = a[n]['size'] == b[n]['size']
        print(f'{n:22} nobits {a[n]["size"]} {b[n]["size"]} {"same" if same else "DIFFER"}'); continue
    if da == db:
        print(f'{n:22} {len(da):9} same'); continue
    first = next((i for i in range(min(len(da), len(db))) if da[i] != db[i]), min(len(da), len(db)))
    ndiff = sum(1 for i in range(min(len(da), len(db))) if da[i] != db[i])
    extra = ''
    if n == '.symtab':
        ka = collections.Counter((s[0], s[1], s[2], s[3], s[5]) for s in sa); kb = collections.Counter((s[0], s[1], s[2], s[3], s[5]) for s in sb)
        kva = collections.Counter(sa); kvb = collections.Counter(sb)
        moved = sum(1 for i in range(min(len(sa), len(sb))) if sa[i][0] != sb[i][0])
        extra = f' entries {len(sa)} {len(sb)}; same set but for values: {ka == kb}; same set with values: {kva == kvb}; places with another name: {moved}'
    if n.startswith('.rela'):
        ra, rb = relocs(a, n, sa), relocs(b, n, sb)
        same_order_noaddend = [(x[0], x[1], x[2]) for x in ra] == [(x[0], x[1], x[2]) for x in rb]
        same_set = collections.Counter(ra) == collections.Counter(rb)
        same_set_noaddend = collections.Counter((x[0], x[1], x[2]) for x in ra) == collections.Counter((x[0], x[1], x[2]) for x in rb)
        addend_diff = sum(1 for x, y in zip(ra, rb) if (x[0], x[1], x[2]) == (y[0], y[1], y[2]) and x[3] != y[3])
        bysec = collections.Counter(x[2][1] if not x[2][0] else 'named' for x, y in zip(ra, rb) if x != y)
        extra = f' entries {len(ra)} {len(rb)}; same order but for addends: {same_order_noaddend}; same set: {same_set}; same set but for addends: {same_set_noaddend}; addends that differ in place: {addend_diff}; differing entries by target: {dict(bysec)}'
    print(f'{n:22} {len(da):9} {len(db):9} DIFFER first at {first}, {ndiff} bytes differ{extra}')
