# count.py: joins the instrumented driver's dumps with callgrind's counts by object and offset.
# Every block and edge of a covered function gets its number of runs, and every emitted operation its cause.
import re, subprocess, sys, collections, os
NONE, RELOAD, STORE, REMAT, TWO, RESULT, FIXED, BORROW, HOME, EDGE, KSTORE, KLOAD, PLOAD, PLANTED = range(14)
CAUSE = ['-', 'reload', 'store', 'remat', 'two-address copy', 'result copy', 'fixed register', 'borrowed register', 'home write', 'phi move',
         'kept: store', 'kept: load', 'part: load', 'planted']
CONSTS = {}
def consts(tree):
    # the operations' numbers, from the enum itself
    if not CONSTS:
        n = 0
        t = re.sub(r'//[^\n]*', '', open(tree + '/src/buster/compiler/c_wavefront_opt_b2_layout.h').read())
        body = re.search(r'enum WfB2MachOp\w*\s*\{(.*?)\};', t, re.S) or re.search(r'\{([^{}]*WF_MOP2_NOP.*?)\};', t, re.S)
        for item in body.group(1).split(','):
            item = item.strip()
            if item:
                m = re.match(r'(\w+)\s*(?:=\s*(\w+))?$', item)
                n = int(m.group(2), 0) if m.group(2) and m.group(2)[0].isdigit() else CONSTS[m.group(2)] if m.group(2) else n
                CONSTS[m.group(1)] = n; n += 1
    return CONSTS

class Op:
    __slots__ = ('off', 'where', 'kind', 'at', 'vmop', 'cause', 'val', 'vop', 'pop', 'flags', 'op', 'width', 'label', 'edge', 'n', 'rd', 'wr', 'text')
class Fn: pass

MEM = re.compile(r'\(|^%[fg]s:|^0x[0-9a-f]+$|^\*0x')
def access(text):
    # loads and stores of one run of an instruction, as callgrind counts them (an operand that is read and written is one store)
    p = text.split(None, 1); op = p[0]; args = p[1].split('#')[0].strip() if len(p) > 1 else ''
    args = args.split('<')[0].strip() if op.startswith(('call', 'j')) and '*' not in args else args
    if op in ('lock', 'rep', 'repz', 'repnz', 'notrack', 'data16', 'cs', 'bnd') or op.startswith('rex'): return access(p[1]) if len(p) > 1 else (0, 0)
    parts, depth, cur = [], 0, ''
    for c in args:
        depth += c == '('; depth -= c == ')'
        if c == ',' and depth == 0: parts.append(cur.strip()); cur = ''
        else: cur += c
    if cur.strip(): parts.append(cur.strip())
    if op.startswith(('lea', 'nop', 'prefetch', 'endbr', 'ud2', 'cs')) and not op.startswith('leave'): return 0, 0
    m = [('(' in a) or a.startswith(('%fs:', '%gs:')) for a in parts]
    if op.startswith('call'): return (1 if any(m) else 0), 1
    if op.startswith('ret') or op == 'leave' or op == 'leaveq': return 1, 0
    if op.startswith('push'): return (1 if any(m) else 0), 1
    if op.startswith('pop') and not op.startswith('popcnt'): return 1, (1 if any(m) else 0)
    if not any(m): return 0, 0
    if op.startswith('j'): return 1, 0
    if not m[-1]: return 1, 0
    if op.startswith(('cmp', 'test', 'ucomis', 'comis', 'bt ', 'btl', 'btq')) and not op.startswith('cmpxchg'): return 1, 0
    if op.startswith(('mov', 'set', 'vmov', 'fst', 'fist', 'vextract', 'pextr', 'stmxcsr', 'fnst')): return 0, 1
    if op.startswith(('fld', 'fild', 'mul', 'div', 'imul', 'idiv', 'ldmxcsr')): return 1, 0
    return 0, 1

def disassemble(obj, tables):
    # offset in .text -> instruction. A jump table lies in the code, so its bytes become NOPs first, or objdump loses its place.
    out = {}; tmp = '%s.%d.dis' % (obj, os.getpid()); data = bytearray(open(obj, 'rb').read())
    for l in subprocess.run(['objdump', '-h', obj], capture_output=True, text=True).stdout.splitlines():
        p = l.split()
        if len(p) > 5 and p[1] == '.text': at = int(p[5], 16)
    for a, b in tables: data[at + a:at + b] = b'\x90' * (b - a)
    open(tmp, 'wb').write(data)
    text = subprocess.run(['objdump', '-d', '-j', '.text', '--no-show-raw-insn', tmp], capture_output=True, text=True).stdout; os.remove(tmp)
    for l in text.splitlines():
        i = l.find(':\t')
        if i > 0 and l[0] == ' ': out[int(l[:i], 16)] = l[i + 2:]
    return out

def read_dump(path, obj):
    fns = []; f = None
    for l in open(path):
        p = l.split()
        if p[0] == 'F':
            f = Fn(); fns.append(f); f.name = p[1]
            f.ordinal, f.start, f.bytes, f.nb, f.ne, f.flags, f.entry, f.slots, f.saved = map(int, p[2:11])
            f.blocks = {}; f.order = []; f.stubs = {}; f.tables = []; f.vals = {}; f.ops = []; f.src = {}
        elif p[0] == 'B':
            b, off, depth, term, so, sc = map(int, p[1:7]); f.blocks[b] = (off, depth, term, so, sc); f.order.append(b)
            for k in range(sc): f.src[so + k] = (b, int(p[7 + k]))
        elif p[0] == 'S': f.stubs[int(p[1])] = (int(p[2]), int(p[3]))
        elif p[0] == 'T': f.tables.append((int(p[1]), int(p[1]) + 4 * int(p[2])))
        elif p[0] == 'V': f.vals[int(p[1])] = tuple(map(int, p[2:]))
        elif p[0] == 'O':
            o = Op(); o.off = int(p[1]); o.where = int(p[2]); o.kind = p[3][0]; o.at = int(p[3][1:])
            o.vmop, o.cause, o.val, o.vop, o.pop, o.flags, o.op, o.width, o.label, o.edge = map(int, p[4:14]); f.ops.append(o)
    dis = disassemble(obj, [(f.start + a, f.start + b) for f in fns for a, b in f.tables]); starts = sorted(dis)
    import bisect
    for f in fns:
        ends = [o.off for o in f.ops[1:]] + [f.bytes]
        for o, end in zip(f.ops, ends):
            data = any(a <= o.off < b for a, b in f.tables); o.n = o.rd = o.wr = 0; o.text = []
            if end > o.off and not data:
                for a in starts[bisect.bisect_left(starts, f.start + o.off):bisect.bisect_left(starts, f.start + end)]:
                    r, w = access(dis[a]); o.n += 1; o.rd += r; o.wr += w; o.text.append((a - f.start, dis[a], r, w))
    return fns

def read_callgrind(path):
    cost = collections.defaultdict(lambda: [0, 0, 0]); jumps = collections.defaultdict(list); calls = collections.Counter()
    ob = ''; skip = False; pend = None; total = [0, 0, 0]; objs = collections.defaultdict(lambda: [0, 0, 0]); names = {}; fn = ''
    for l in open(path):
        c = l[0]
        if c == '0' and l[1] == 'x':
            p = l.split(); a = int(p[0], 16)
            if skip: skip = False; continue
            if pend: jumps[(ob, a)].append(pend); pend = None; continue
            v = [int(x) for x in p[1:4]] + [0, 0, 0]
            t = cost[(ob, a)]; names.setdefault((ob, a), fn)
            for k in range(3): t[k] += v[k]; total[k] += v[k]; objs[ob][k] += v[k]
        elif l.startswith('ob='): ob = l[3:].strip()
        elif l.startswith('fn='): fn = l[3:].strip()
        elif l.startswith('calls='): skip = True; calls[int(l.split()[1], 16)] += int(l[6:].split()[0])
        elif l.startswith('jump='):
            n, t = l[5:].split()[:2]; pend = (int(n), int(t, 16), None)
        elif l.startswith('jcnd='):
            n, t = l[5:].split()[:2]; x, y = n.split('/'); pend = (int(x), int(t, 16), int(y))
        elif l.startswith('totals:'): want = [int(x) for x in l.split()[1:4]]
    assert total == want, (total, want)
    return cost, jumps, total, objs, names, calls

def symbols(path):
    out = collections.defaultdict(list)
    for l in subprocess.run(['nm', '-f', 'sysv', path], capture_output=True, text=True).stdout.splitlines():
        p = [x.strip() for x in l.split('|')]
        if len(p) == 7 and p[3] == 'FUNC' and p[1]: out[p[0]].append(int(p[1], 16))
    return out

class Unit:
    def __init__(u, name, dump, obj, exe_syms):
        u.name = name; u.fns = read_dump(dump, obj); own = symbols(obj); bases = collections.Counter()
        for f in u.fns:
            f.unit = name; assert f.start in own[f.name], (name, f.name, f.start, own[f.name])
            if len(own[f.name]) == 1 and len(exe_syms[f.name]) == 1: bases[exe_syms[f.name][0] - f.start] += 1
        assert len(bases) <= 1, (name, bases.most_common(3))
        u.base = next(iter(bases), None)
        for f in u.fns: f.base = u.base + f.start if u.base is not None else None

class Counts:
    # f.seg[b]: runs after the block's 0th, 1st, ... call; f.edge[e] = (low, high); f.bad: what the static count doesn't give
    pass

def count_fn(f, exe, cost, jumps, K):
    c = Counts(); c.calls = 0; c.ir = [0, 0, 0]; CALLS = c.CALLS = (K['WF_MOP2_CALL_REL'], K['WF_MOP2_CALL_IND'])
    get = lambda off: cost.get((exe, f.base + off), (0, 0, 0))
    c.per = []; by_block = collections.defaultdict(list); jout = collections.defaultdict(int); jind = {}
    for i, o in enumerate(f.ops):
        t = [0, 0, 0]
        for a, text, r, w in o.text:
            g = get(a)
            for k in range(3): t[k] += g[k]
        c.per.append(t)
        for k in range(3): c.ir[k] += t[k]
        if o.n: by_block[o.where].append(i)
        if o.n and o.op in (K['WF_MOP2_JMP'], K['WF_MOP2_JCC']):
            a = o.text[-1][0]
            taken = get(a)[0] if o.op == K['WF_MOP2_JMP'] else sum(j[0] for j in jumps.get((exe, f.base + a), ()))
            jout[(o.where, o.label)] += taken
        elif o.n and o.op == K['WF_MOP2_JMP_IND']:
            jind[o.where] = [(n, t - f.base) for n, t, _ in jumps.get((exe, f.base + o.text[-1][0]), ())]
    c.runs = get(0)[0]; c.by_block = by_block
    # runs of each block's parts: a call may not return, or return twice
    c.seg = {}
    first = lambda i: get(f.ops[i].text[0][0])[0]
    for b in f.order:
        ids = by_block.get(b, []); seg = [first(ids[0])] if ids else []
        for j, i in enumerate(ids):
            if f.ops[i].op in CALLS: seg.append(first(ids[j + 1]) if j + 1 < len(ids) else None)
        c.seg[b] = seg
    # edges
    c.edge = {}; c.amb = []; ne, nb = f.ne, f.nb
    stub_of = {e: l for l, (e, off) in f.stubs.items()}
    changed = True
    blk_in = collections.defaultdict(list)
    for e, (s, t) in f.src.items(): blk_in[t].append(e)
    c.blk_in = blk_in
    def label_of(e): return stub_of.get(e, f.src[e][1])
    label_off = lambda l: f.stubs[l][1] if l in f.stubs else f.blocks[l][0]
    def ends(b):
        s = c.seg[b]
        if s and s[-1] is None and s[-2] == 0: return 0, 0
        if s: return (s[-1], s[-1]) if s[-1] is not None else None
        ins = blk_in.get(b, [])
        if b == f.entry and not ins: return c.runs, c.runs
        if any(e not in c.edge for e in ins): return None
        add = c.runs if b == f.entry else 0
        return sum(c.edge[e][0] for e in ins) + add, sum(c.edge[e][1] for e in ins) + add
    done = set(); progress = True; c.assumed = []
    while progress:
        progress = False
        for b in f.order:
            if b in done: continue
            off, depth, term, so, sc = f.blocks[b]
            if sc == 0: done.add(b); progress = True; continue
            end = ends(b)
            if end is None:
                # the last thing is a call: it returned as often as the only way on ran, if that shows
                t = f.src[so][1]
                if c.seg[b] and sc == 1 and c.seg[t] and all(e in c.edge or e == so for e in blk_in[t]):
                    n = c.seg[t][0] - sum(c.edge[e][0] for e in blk_in[t] if e != so) - (c.runs if t == f.entry else 0); end = (n, n)
                elif c.seg[b] and len(c.seg[b]) > 1 and sc == 1: end = None
                else: end = None
            if end is None: continue
            groups = collections.OrderedDict()
            for e in range(so, so + sc): groups.setdefault(label_of(e), []).append(e)
            if sc == 1: c.edge[so] = end
            else:
                follow = None; out = 0; n = {}
                if b in jind:
                    at = collections.defaultdict(list)
                    for l in groups: at[label_off(l)].append(l)
                    for l in groups: n[l] = [jout[(b, l)], jout[(b, l)]]
                    seen = set()
                    for cnt, t in jind[b]:
                        ls = at.get(t)
                        assert ls, (f.name, b, t)
                        for l in ls:
                            n[l][1] += cnt
                            if len(ls) == 1: n[l][0] += cnt
                            elif l not in seen: c.amb.append((b, label_of(groups[l][0]), cnt)); seen.add(l)
                else:
                    taken = {l: jout[(b, l)] for l in groups}
                    # what falls through goes where the last jump doesn't: the way laid out next, whose own jump, if any, is there too
                    fall = [e for e in range(so, so + sc) if by_block.get(nb + e)]
                    extra = {}
                    for e in fall: extra[e] = first(by_block[nb + e][0])
                    rest = end[0] - sum(taken.values()) - sum(extra.values())
                    for l in groups: n[l] = [taken[l] + sum(extra.get(e, 0) for e in groups[l])] * 2
                    if rest:
                        k = f.order.index(b); nxt = f.order[k + 1] if k + 1 < len(f.order) else None
                        assert nxt in groups and nxt not in f.stubs, (f.name, b, rest, end, taken, extra)
                        n[nxt] = [n[nxt][0] + rest] * 2
                for l, es in groups.items():
                    for k, e in enumerate(es): c.edge[e] = tuple(n[l]) if k == 0 else (0, 0)
            done.add(b); progress = True
        if not progress:
            for b in f.order:
                if b not in done and c.seg[b] and c.seg[b][-1] is None:
                    c.seg[b][-1] = c.seg[b][-2]; c.assumed.append(b); progress = True; break
    c.open = [b for b in f.order if b not in done]
    return c

def flow(f, c):
    # a block runs as often as the edges into it, and an ambiguous edge between its bounds
    bad = []
    for b in f.order:
        ins = c.blk_in.get(b, []); add = c.runs if b == f.entry else 0
        if not c.seg[b] or any(e not in c.edge for e in ins): continue
        lo, hi = sum(c.edge[e][0] for e in ins) + add, sum(c.edge[e][1] for e in ins) + add
        if not lo <= c.seg[b][0] <= hi: bad.append((b, c.seg[b][0], lo, hi))
    return bad

def static_check(f, c, K):
    # an instruction outside code that branches inside itself runs as often as its block's part or its edge
    off = []; CALLS = c.CALLS
    for w, ids in c.by_block.items():
        n = c.runs if w == -1 else None
        if 0 <= w < f.nb: seg = c.seg[w]; k = 0
        elif w >= 0:
            e = w - f.nb; e -= f.ne if e >= f.ne else 0
            if e not in c.edge: continue
            n = c.edge[e][0]
            if c.edge[e][0] != c.edge[e][1]: continue
        for i in ids:
            o = f.ops[i]; want = seg[k] if n is None else n
            t = c.per[i]
            if want is not None and (t[0] != want * o.n or t[1] != want * o.rd or t[2] != want * o.wr): off.append((i, want, t))
            if 0 <= w < f.nb and o.op in CALLS: k += 1
    return off
