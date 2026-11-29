# reorder.py CAPTURE STREAM.i OUT [COL_TRACE [ORDERS.txt NAME,NAME...]]: sqlite3.c's own expression statements and `if` heads as a valid unit
# in several orders, for the unchanged tape generator.
#
# The unit is STREAM.i as it is, then functions appended that hold the statements (1,000 a function), each
# function declaring the locals its statements name. A local is renamed by its binding (the function it came from,
# its name, its type and its frame slot), so that statements from different functions can stand side by side; its
# declaration is spelled from the generator's type table (a typedef's name where one names the type). A statement
# whose tokens this can't spell or whose names are not visible at the unit's end is left out; so is one the
# generator leaves the unit for (found by compiling: COL_TRACE is col_main's binary, which prints the token it
# bailed at). An `if` head gets an empty statement after it.
#
# Orders: source (as they come in the unit), sorted (by their token kinds, so that a statement follows the one most
# like it at its start), shuffled (a fixed pseudo-random order), windowed (sorted inside each run of 2,048
# statements of the source order), sorted2 (sorted by kinds and, where those are the same, by each name's binding kind
# and type's class and each member's class and offset). OUT gets NAME.i and NAME.statements.txt (a line a statement in the file's order:
# its body's index among the capture's bodies, its token count, its first token in NAME.i's stream).
import collections, os, random, struct, subprocess, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'trace'))
import steps

S = steps.load(sys.argv[1])
stream = sys.argv[2]; out = sys.argv[3]
col_trace = sys.argv[4] if len(sys.argv) > 4 else None
I = steps.intervals(S)
N = S.names; K = S.K
strings = open(sys.argv[1] + '/strings.bin', 'rb').read()
strbytes = open(sys.argv[1] + '/strbytes.bin', 'rb').read()
BASIC = ['void', '_Bool', 'char', 'signed char', 'unsigned char', 'short', 'unsigned short', 'int', 'unsigned', 'long', 'unsigned long', 'long long', 'unsigned long long', 'float', 'double', None,
         None, '__int128', 'unsigned __int128', None, '__builtin_va_list']
SKIP_NAMES = {'__func__', '__FUNCTION__', '__PRETTY_FUNCTION__', 'va_start', 'va_end', 'va_copy', '__builtin_va_start', '__builtin_va_end', '__builtin_va_copy', '__builtin_alloca', 'alloca'}
SKIP_KINDS = {K[x] for x in ('return', 'goto', 'break', 'continue', '__builtin_va_arg', '__label__', '__asm__', 'case', 'default', 'for', 'while', 'do', 'switch')}

# a typedef's name for a type handle (the first seen)
typedef_of = {}
for i, k in enumerate(S.kinds):
    if k == S.IDENT:
        b = steps.binding(S, i)
        if b[1] == steps.V_TYPEDEF: typedef_of.setdefault(b[0] & ~8, S.idents[S.data[i]])

def declare(handle, name):
    # the tokens of a declaration of `name` with this type, or None
    const = ['const'] if handle & 8 else []
    h = handle & ~8
    if h in typedef_of: return const + [typedef_of[h], name]
    depth = h & 7; base = h >> 4
    t = S.types[base]
    stars = ['*'] * depth
    if t[0] == 0:
        if base >= len(BASIC) or BASIC[base] is None: return None
        return const + BASIC[base].split() + stars + [name]
    if t[0] in (1, 2):
        if (h & ~7) in typedef_of: return const + [typedef_of[h & ~7]] + stars + [name]
        if t[10] == 0: return None
        return const + ['struct' if t[0] == 1 else 'union', S.idents[t[10]]] + stars + [name]
    if t[0] == 3:
        if t[8] == 0 or (t[1] & 0x20): return None
        if depth == 0: inner = declare(t[7], name)
        else: return None
        return inner + ['[', str(t[8]), ']'] if inner else None
    return None

def number(idx):
    bits, ty, _ = S.numbers[idx]
    if ty <= 5: return str(bits) + ['', 'u', 'l', 'ul', 'll', 'ull'][ty]
    if ty == 6:
        v = struct.unpack('<f', struct.pack('<I', bits & 0xffffffff))[0]
        s = '%.9g' % v
        return None if ('n' in s or 'i' in s) else (s if ('.' in s or 'e' in s) else s + '.0') + 'f'
    if ty == 7:
        v = struct.unpack('<d', struct.pack('<Q', bits))[0]
        s = '%.17g' % v
        return None if ('n' in s or 'i' in s) else (s if ('.' in s or 'e' in s) else s + '.0')
    return None

def string(idx):
    off, length, prefix = struct.unpack_from('<IIB', strings, idx * 12)
    if prefix != 0: return None
    o = ['"']
    for c in strbytes[off:off + length]:
        if c == 0x5c: o.append('\\\\')
        elif c == 0x22: o.append('\\"')
        elif c == 0x0a: o.append('\\n')
        elif c == 0x09: o.append('\\t')
        elif 0x20 <= c < 0x7f and c != 0x3f: o.append(chr(c))
        else: o.append('\\%03o' % c)
    o.append('"')
    return ''.join(o)

# the candidate statements
fn = -1
cands = []     # (body index, p0, p1, tokens, locals: {var name: declaration tokens})
var_names = {}
body_index = -1
refused = collections.Counter()
for x in I:
    if x[0] == 'enter': fn += 1
    if x[0] != 'body': continue
    body_index += 1
    p0, p1 = x[1], x[2]
    first = N[S.kinds[p0]]
    is_if = first == 'if'
    if not is_if:
        if first in ('{', '}', ';') or S.kinds[p0] >= K['void'] or (p1 - p0 == 9 and steps.shape(S, p0, p1) == '( ( void ) ( n ) ) ;'): continue
        if S.kinds[p0] == S.IDENT and (N[S.kinds[p0 + 1]] == ':' or steps.binding(S, p0)[1] == steps.V_TYPEDEF): continue
        if N[S.kinds[p1 - 1]] != ';': refused['no ;'] += 1; continue
    toks = []; locs = {}; ok = True
    for i in range(p0, p1):
        k = S.kinds[i]
        if k in SKIP_KINDS: ok = False; refused['keyword'] += 1; break
        if k == S.IDENT:
            name = S.idents[S.data[i]]
            if name in SKIP_NAMES: ok = False; refused['name'] += 1; break
            if S.kinds[i - 1] in (S.DOT, S.ARROW): toks.append(name); continue
            b = steps.binding(S, i)
            if b[1] in (steps.V_LOCAL, steps.V_ADDR_LOCAL):
                key = (fn, S.data[i], b[0], b[5])
                v = var_names.setdefault(key, 'v%d_%s' % (len(var_names), name))
                d = declare(b[0], v)
                if d is None: ok = False; refused['a local\'s type'] += 1; break
                locs[v] = d; toks.append(v)
            elif b[1] in (steps.V_GLOBAL, steps.V_ADDR_GLOBAL, steps.V_GOT):
                if b[6] < len(S.syms) and S.syms[b[6]][3] != 0: ok = False; refused['a function\'s static object'] += 1; break
                toks.append(name)
            else: toks.append(name)
        elif k == S.INT: toks.append(str(S.data[i]))
        elif k == S.NUMBER:
            s = number(S.data[i])
            if s is None: ok = False; refused['a constant'] += 1; break
            toks.append(s)
        elif k == S.STRING:
            s = string(S.data[i])
            if s is None: ok = False; refused['a string'] += 1; break
            toks.append(s)
        else: toks.append(N[k])
    if not ok: continue
    if is_if: toks.append(';')
    cands.append((body_index, p0, p1, toks, locs))
print('%d candidate statements, %d tokens; refused: %s' % (len(cands), sum(c[2] - c[1] for c in cands), dict(refused)))

original = open(stream).read()
CHUNK = 1000
def write(name, order):
    # returns the token ranges of what is appended: (first token, last token + 1, kind, candidate index or variable)
    ranges = []
    at = len(S.kinds) - 1      # the stream's tokens before its end
    lines = [original, '\n']
    listing = []
    for c0 in range(0, len(order), CHUNK):
        chunk = order[c0:c0 + CHUNK]
        lines.append('void buster_reorder_%d ( void ) {\n' % (c0 // CHUNK)); at += 6
        decls = {}
        for ci in chunk: decls.update(cands[ci][4])
        for v, d in decls.items():
            lines.append(' '.join(d) + ' ;\n'); ranges.append((at, at + len(d) + 1, 'decl', v)); at += len(d) + 1
        for ci in chunk:
            toks = cands[ci][3]
            lines.append(' '.join(toks) + '\n'); ranges.append((at, at + len(toks), 'stmt', ci)); listing.append((cands[ci][0], cands[ci][2] - cands[ci][1], at)); at += len(toks)
        lines.append('}\n'); at += 1
    with open('%s/%s.i' % (out, name), 'w') as f: f.write(''.join(lines))
    with open('%s/%s.statements.txt' % (out, name), 'w') as f:
        for b, n, t in listing: f.write('%d %d %d\n' % (b, n, t))
    return ranges

dropped = set()
if col_trace:
    # leave out what the generator leaves the unit for, one compile a find
    os.makedirs(out + '/probe', exist_ok=True)
    rounds = 0
    while True:
        order = [i for i in range(len(cands)) if i not in dropped]
        ranges = write('probe', order)
        r = subprocess.run([col_trace, out + '/probe.i', '--dump', out + '/probe'], capture_output=True, text=True)
        if r.returncode == 0: break
        where = [l for l in r.stderr.splitlines() if l.startswith('bail at token')]
        reason = [l for l in r.stderr.splitlines() if l.startswith('bail:')]
        if not where: print('the probe failed without a place:', r.stderr[:300]); sys.exit(1)
        t = int(where[0].split()[-1])
        hit = [q for q in ranges if q[0] <= t < q[1]]
        if not hit:
            # past a statement's end: the statement before
            before = [q for q in ranges if q[1] <= t]
            hit = [before[-1]] if before else []
        if not hit: print('a bail at token %d outside what was appended: %s' % (t, reason)); sys.exit(1)
        a, b, kind, what = hit[0]
        if kind == 'stmt': gone = {what}
        else: gone = {ci for ci in order if what in cands[ci][4]}
        dropped |= gone
        rounds += 1
        if rounds <= 12 or rounds % 50 == 0: print('  left out %d (%s): %s | %s' % (len(gone), kind, reason[0] if reason else '', ' '.join(cands[next(iter(gone))][3])[:90]))
        if rounds > 3000: print('too many'); sys.exit(1)
    print('%d statements left out after %d compiles' % (len(dropped), rounds))
kept = [i for i in range(len(cands)) if i not in dropped]
I_body_cp = [x[3] for x in I if x[0] == 'body']
print('%d statements kept, %d tokens' % (len(kept), sum(cands[i][2] - cands[i][1] for i in kept)))
kinds_of = {i: S.kinds[cands[i][1]:cands[i][2]] for i in kept}
write('source', kept)
write('sorted', sorted(kept, key=lambda i: kinds_of[i]))
r = kept[:]; random.Random(3743).shuffle(r)
write('shuffled', r)
w = []
for c0 in range(0, len(kept), 2048): w += sorted(kept[c0:c0 + 2048], key=lambda i: kinds_of[i])
write('windowed', w)
# sorted by kinds, and where two statements' kinds are the same by their names' binding kinds and types' classes
cp_of = {i: I_body_cp[cands[i][0]] for i in kept}
write('sorted2', sorted(kept, key=lambda i: (kinds_of[i], tuple(repr(steps.word(S, t, 2, cp_of[i])) for t in range(cands[i][1], cands[i][2])))))
# more orders, from mkorders.py's orders.txt (a line an order: its name, then the kept statements' body indices)
if len(sys.argv) > 6:
    by_body = {cands[i][0]: i for i in kept}
    wanted = set(sys.argv[6].split(','))
    for l in open(sys.argv[5]):
        name, rest = l.split(' ', 1)
        if name in wanted:
            write(name, [by_body[int(b)] for b in rest.split()])
            print('wrote', name)
with open(out + '/kept.txt', 'w') as f:
    for i in kept: f.write('%d\n' % cands[i][0])
