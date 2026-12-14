# learn.py DIR [OUT]: templates from the capture. The statement bodies are grouped by their semantic key (steps.py's
# level 1, with a return's function result type and a statement's frame parity added); for a key with two instances
# or more, the bytes the generator wrote for them are compared: where they differ, a field is looked for whose value
# is, in every instance, a parameter of the instance plus a constant:
#   disp    a local named by one of the statement's tokens: its displacement from rbp (1 or 4 bytes)
#   frame   the frame's depth where the statement starts (a temporary's slot)
#   base    the statement's own place in .text (a jump chain's link to an earlier jump of the statement)
#   call    a pc-relative reference to a function named by one of its tokens and already defined
# and the relocations and fixups made for an instance must be the first instance's, each naming the symbol of one of
# the statement's tokens (or one symbol in all instances), with one addend (or a string's place).
# A key whose instances are all rebuilt byte for byte from the first instance's bytes and such fields is a template.
# Prints what the templates cover; with OUT, writes them for stamp.c.
import bisect, collections, struct, sys
import steps

S = steps.load(sys.argv[1])
OUT = sys.argv[2] if len(sys.argv) > 2 else None
I = steps.intervals(S)
N = S.names; K = S.K
bodies = [x for x in I if x[0] == 'body']
rel_off = [r[0] for r in S.relocs]; fix_off = [f[0] for f in S.fixups]
STRINGS_SECTION = 3

# each function's result type, by its entry mark
fn_result = {}
sym_at = {}
for si, s in enumerate(S.syms):
    if s[6] == 1 and (s[7] & 0x80) == 0: sym_at[s[0]] = si   # section text, not a section's own symbol
cur = None
result_of = {}
for n, x in enumerate(I):
    if x[0] == 'enter':
        start = (x[3] + 15) & ~15
        si = sym_at.get(start)
        cur = S.types[S.syms[si][4] >> 4][7] if si is not None else None   # the function type's inner: its result
    elif x[0] == 'body': result_of[x[6]] = cur

def context(x):
    k = N[S.kinds[x[1]]]
    if k == 'return': return ('result', result_of.get(x[6]))
    return None

def key_of(x):
    return (steps.key(S, x[1], x[2], 1, x[3]), context(x))

groups = collections.defaultdict(list)
for x in bodies: groups[key_of(x)].append(x)

def params(x):
    kind, p0, p1, c0, c1, snap, mi = x
    disp = {}; sym = {}
    for i in range(p0, p1):
        if S.kinds[i] != S.IDENT or S.kinds[i - 1] in (S.DOT, S.ARROW): continue
        b = steps.binding(S, i)
        if b[1] in (steps.V_LOCAL, steps.V_ADDR_LOCAL): disp[i - p0] = b[5]
        elif b[1] in (steps.V_GLOBAL, steps.V_ADDR_GLOBAL, steps.V_GOT): sym[i - p0] = b[6]
    return disp, sym, S.marks[mi][2], c0

def s32(b): return struct.unpack('<i', b)[0]
def s8(b): return struct.unpack('<b', b)[0]

def learn(g):
    # returns (status, fields, relocs, fixups)
    L = g[0][4] - g[0][3]
    if any(x[4] - x[3] != L for x in g): return 'length', None
    codes = [steps.code(S, x) for x in g]
    P = [params(x) for x in g]
    first = codes[0]
    differ = [p for p in range(L) if any(c[p] != first[p] for c in codes)]
    fields = []
    covered = set()
    differ_set = set(differ)
    for p in differ:
        if p in covered: continue
        found = None
        alone = (p + 1) not in differ_set
        if alone:
            # one byte differs by itself: a byte's field first
            v = [s8(c[p:p + 1]) for c in codes]
            for j in P[0][0]:
                if all(j in P[n][0] for n in range(len(g))) and len({v[n] - P[n][0][j] for n in range(len(g))}) == 1: found = ('disp', p, 1, j, v[0] - P[0][0][j]); break
            if not found and len({v[n] + P[n][2] for n in range(len(g))}) == 1: found = ('frame', p, 1, 0, v[0] + P[0][2])
        for start in (() if found else (p, p - 1, p - 2, p - 3)):
            if start < 0 or start + 4 > L or any(q in covered for q in range(start, start + 4)): continue
            v = [s32(c[start:start + 4]) for c in codes]
            # a local's displacement
            for j in P[0][0]:
                if all(j in P[n][0] for n in range(len(g))) and len({v[n] - P[n][0][j] for n in range(len(g))}) == 1: found = ('disp', start, 4, j, v[0] - P[0][0][j]); break
            if found: break
            if len({v[n] + P[n][2] for n in range(len(g))}) == 1: found = ('frame', start, 4, 0, v[0] + P[0][2]); break
            if len({v[n] - P[n][3] for n in range(len(g))}) == 1: found = ('base', start, 4, 0, v[0] - P[0][3]); break
            for j in P[0][1]:
                if all(j in P[n][1] for n in range(len(g))):
                    t = [S.syms[P[n][1][j]] for n in range(len(g))]
                    if all(tt[6] == 1 for tt in t) and len({v[n] + P[n][3] - t[n][0] for n in range(len(g))}) == 1: found = ('call', start, 4, j, v[0] + P[0][3] - t[0][0]); break
            if found: break
        if not found:
            v = [s8(c[p:p + 1]) for c in codes]
            for j in P[0][0]:
                if all(j in P[n][0] for n in range(len(g))) and len({v[n] - P[n][0][j] for n in range(len(g))}) == 1: found = ('disp', p, 1, j, v[0] - P[0][0][j]); break
            if not found and len({v[n] + P[n][2] for n in range(len(g))}) == 1: found = ('frame', p, 1, 0, v[0] + P[0][2])
        if not found: return 'field', None
        fields.append(found)
        covered.update(range(found[1], found[1] + found[2]))
    # relocations and fixups
    def records(x, offs, recs):
        a = bisect.bisect_left(offs, x[3]); b = bisect.bisect_left(offs, x[4])
        return recs[a:b]
    out = []
    for offs, recs, what in ((rel_off, S.relocs, 'reloc'), (fix_off, S.fixups, 'fixup')):
        R = [records(x, offs, recs) for x in g]
        if any(len(r) != len(R[0]) for r in R): return what + ' count', None
        for q in range(len(R[0])):
            if len({R[n][q][0] - g[n][3] for n in range(len(g))}) != 1 or len({R[n][q][3] for n in range(len(g))}) != 1: return what + ' place', None
            syms = [R[n][q][1] for n in range(len(g))]
            src = None
            if len(set(syms)) == 1: src = ('same', syms[0])
            for j in P[0][1]:
                if all(j in P[n][1] and P[n][1][j] == syms[n] for n in range(len(g))): src = ('token', j); break
            if src is None: return what + ' symbol', None
            addends = {R[n][q][2] for n in range(len(g))}
            if len(addends) == 1: add = ('same', R[0][q][2])
            elif src[0] == 'same' and S.syms[syms[0]][6] == STRINGS_SECTION: add = ('string', 0)
            else: return what + ' addend', None
            out.append((what, R[0][q][0] - g[0][3], R[0][q][3], src, add))
    return 'template', (fields, out)

BT = sum(x[2] - x[1] for x in bodies)
stat_n = collections.Counter(); stat_t = collections.Counter(); stat_keys = collections.Counter()
templates = {}
field_kinds = collections.Counter()
why = collections.defaultdict(list)
for k, g in groups.items():
    if len(g) < 2:
        stat_n['once'] += 1; stat_t['once'] += g[0][2] - g[0][1]; stat_keys['once'] += 1; continue
    status, t = learn(g)
    stat_keys[status] += 1
    stat_n[status] += len(g) - 1; stat_t[status] += sum(x[2] - x[1] for x in g[1:])
    stat_n['first'] += 1; stat_t['first'] += g[0][2] - g[0][1]
    if status == 'template':
        templates[k] = (g, t)
        for f in t[0]: field_kinds[(f[0], f[2])] += len(g)
        for r in t[1]: field_kinds[(r[0], r[3][0], r[4][0])] += len(g)
    else:
        why[status].append((sum(x[2] - x[1] for x in g), len(g), steps.shape(S, g[0][1], g[0][2])))
print('%d bodies, %d tokens, %d keys' % (len(bodies), BT, len(groups)))
for s in ('once', 'first', 'template', 'length', 'field', 'reloc count', 'reloc place', 'reloc symbol', 'reloc addend', 'fixup count', 'fixup place', 'fixup symbol', 'fixup addend'):
    if stat_n[s]: print('  %-13s %6d keys %6d statements %7d tokens (%.1f%%)' % (s, stat_keys[s], stat_n[s], stat_t[s], 100.0 * stat_t[s] / BT))
print('fields and records over the templates\' instances:', dict(field_kinds))
for s, l in why.items():
    l.sort(reverse=True)
    print('not templates (%s):' % s)
    for t, n, sh in l[:8]: print('   %5d tokens %4d instances: %s' % (t, n, sh[:110]))

if OUT:
    # templates.bin: for stamp.c. A record a template, then a record a body in source order.
    ids = {}
    blob = bytearray()
    tlist = sorted(templates.items(), key=lambda kv: -sum(x[2] - x[1] for x in kv[1][0]))
    with open(OUT + '/templates.txt', 'w') as f:
        for n, (k, (g, (fields, recs))) in enumerate(tlist, 1):
            ids[k] = n
            code = steps.code(S, g[0])
            P0 = params(g[0])
            f.write('T %d %d %d %d %d %s\n' % (n, len(g), g[0][2] - g[0][1], len(code), len(fields) + len(recs), code.hex() if code else '-'))
            for kind, pos, width, tok, const in fields:
                f.write('F %s %d %d %d %d\n' % (kind, pos, width, tok, const))
            for what, pos, rtype, src, add in recs:
                f.write('R %s %d %d %s %d %s %d\n' % (what, pos, rtype, src[0], src[1], add[0], add[1]))
    with open(OUT + '/bodies.txt', 'w') as f:
        for x in bodies:
            c = context(x)
            f.write('%d %d %d %d %d %d %d\n' % (x[1], x[2], x[3], x[4], S.marks[x[6]][2], ids.get(key_of(x), 0), (c[1] or 0) if c else 0))
    print('wrote %d templates for %d bodies' % (len(tlist), len(bodies)))
