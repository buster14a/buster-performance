# mix.py PIPE4.s HIST FORMS.json INSTR_A_TOKEN [v]: execution limits of the counted instructions on Zen 4 and Zen 5, loop by loop.
import sys, re, json, itertools, collections
asm, hist, F, ipt = sys.argv[1], sys.argv[2], json.load(open(sys.argv[3])), float(sys.argv[4])
cnt = {int(a, 16): int(c) for a, c in (l.split() for l in open(hist))}
ins = {}
for l in open(asm):
    m = re.match(r'^ *([0-9a-f]+):\t(.*)$', l)
    if m and int(m[1], 16) in cnt: ins[int(m[1], 16)] = m[2].split('#')[0].strip()
tok = sum(cnt.values()) / ipt
MEM = {'ZMMWORD': 'M512', 'YMMWORD': 'M256', 'XMMWORD': 'M128', 'QWORD': 'M64', 'DWORD': 'M32', 'WORD': 'M16', 'BYTE': 'M8'}
def ops(s):
    out, dep, cur = [], 0, ''
    for c in s:
        if c == '[': dep += 1
        if c == ']': dep -= 1
        if c == ',' and dep == 0: out.append(cur); cur = ''
        else: cur += c
    return out + [cur] if cur else out
def typ(o):
    o = o.strip(); w = o.split()[0] if o else ''
    if '[' in o:
        b = re.search(r'\{(1to\d+)\}', o)
        return (MEM.get(w, 'M64') + ('_' + b[1] if b else ''))
    o = o.split('{')[0]
    if re.match(r'[xyz]mm', o): return o[0].upper() + 'MM'
    if re.match(r'k[0-7]$', o): return 'K'
    if re.match(r'(r\w\w?|r\d+)$', o): return 'R64'
    if re.match(r'(e\w\w|r\d+d)$', o): return 'R32'
    if re.match(r'r\d+w$|[abcds][xip]$', o): return 'R16'
    if re.match(r'r\d+b$|\w+l$|[abcd]h$', o): return 'R8'
    return 'I8'
unmatched = collections.Counter()
def form(t):
    p = t.split(None, 1); n = p[0]; o = ops(p[1]) if len(p) > 1 else []
    ty = [typ(x) for x in o]; z = any('{z}' in x for x in o); k = bool(o) and re.search(r'\{k\d\}', p[1]) is not None
    m = re.match(r'vpcmp(eq|lt|le|neq|nlt|nle|gt)(u?)([bwdq])$', n)
    if m and ty[0] == 'K' and not (m[1] in ('eq', 'gt') and not m[2]): n = 'vpcmp' + m[2] + m[3]; ty.append('I8')
    N = n.upper()
    tys = ty[:1] + (['K'] if k else []) + ty[1:]
    for nn in ([N + '_Z'] if z else []) + [N, N + '_EVEX', N + '_Z' + '_EVEX']:
        for tt in (tys, ty):
            s = '%s (%s)' % (nn, ', '.join(tt))
            if s in F: return s
    c = [s for s in F if s.startswith(N + ' (') or s.startswith(N + '_')]
    if c and (n[0] == 'v' or n[0] == 'k'):
        w = next((x for x in ty if x in ('ZMM', 'YMM', 'XMM')), '')
        c2 = [s for s in c if w in s] or c
        return sorted(c2, key=lambda s: abs(s.count(',') - len(tys) + 1))[0]
    return None
LD = {'ZEN4': {'M512': 1.0}, 'ZEN5': {'M512': .5}}
def cost(t):
    n = t.split()[0]; o = ops(t.split(None, 1)[1]) if ' ' in t else []; ty = [typ(x) for x in o]
    mem = next((x for x in ty if x[0] == 'M'), None) if n != 'lea' and n != 'nop' else None
    store = mem is not None and ty[0] == mem and not n.startswith(('cmp', 'test', 'bt', 'vptest', 'vucom', 'kortest', 'push'))
    vec = n[0] == 'v' or (n[0] == 'k' and any(x == 'K' for x in ty)); r = {}
    f = form(t)
    if vec and f is None: unmatched[t.split()[0] + ' ' + ','.join(ty)] += 1
    for a in ('ZEN4', 'ZEN5'):
        four = a == 'ZEN4'; x = F[f][a] if f else [.25, 1, '', 1]; w = collections.Counter(); uops = max(1, x[1]); wide = four and ('ZMM' in ty or mem == 'M512')
        if vec:
            for g in filter(None, x[2].split('+')):
                q, pt = g.split('*'); pt = pt.replace('FP', '')
                if pt == '45' and store: continue
                w[pt] += int(q) * (2 if wide else 1)
            if not x[2] and not mem and not (n.startswith('vmov') and ty[0][1:] == 'MM' and ty[-1][1:] == 'MM'): w['0123'] += 2 if wide else 1
            if store: uops = 2 if wide else 1 if not n.startswith('vpcompress') else uops
        elif n not in ('nop', 'data16', 'xchg', 'int3', 'lfence') and not (n in ('mov', 'movzx', 'movsxd', 'movabs') and (mem or ty[-1][0] == 'R')) and n not in ('ret', 'call', 'push', 'pop'): w['alu'] = max(1, (x[0] * (4 if four else 6)) if f and not mem and n in ('imul', 'pext', 'pdep', 'mul', 'bsf', 'bsr') else 1)
        if mem and (not store or (not vec and n not in ('mov', 'movbe'))): w['load'] += (1.0 if four else .5) if mem == 'M512' else .5 if vec else (1 / 3 if four else 1 / 4)
        if mem: w['agu'] += 1 / 3 if four else 1 / 4
        if store: w['store'] += (x[0] if vec and f and not n.startswith('vpcompress') else .5) if vec else .5
        w['disp'] = uops / (6 if four else 8); r[a] = (w, x)
    return r, vec, ty
C = {a: cost(t) for a, t in ins.items()}
# innermost loops: a backward jump that was executed and goes to an executed address
loops = []
for a, t in ins.items():
    m = re.match(r'j\w+\s+([0-9a-f]+)', t)
    if m and int(m[1], 16) <= a and int(m[1], 16) in cnt: loops.append((int(m[1], 16), a))
loops.sort(key=lambda r: r[1] - r[0]); reg = collections.defaultdict(list)
for a in ins: reg[next((l for l in loops if l[0] <= a <= l[1]), (a >> 12, 0))].append(a)
SETS = [''.join(s) for k in range(1, 5) for s in itertools.combinations('0123', k)]
tot = {}; rows = []
for a in ('ZEN4', 'ZEN5'):
    S = 0; why = collections.Counter(); raw = collections.Counter()
    for l, ad in reg.items():
        w = collections.Counter()
        for x in ad:
            for k, v in C[x][0][a][0].items(): w[k] += v * cnt[x]
        lim = {k: w[k] for k in ('disp', 'load', 'agu', 'store')}; lim['alu'] = w['alu'] / (4 if a == 'ZEN4' else 6); lim['45'] = w['45'] / 2
        for s in SETS: lim['FP' + s] = sum(v for k, v in w.items() if k.isdigit() and k != '45' and set(k) <= set(s)) / len(s)
        b = max(lim, key=lim.get); S += lim[b]; why[b if not b.startswith('FP') else 'FP pipes'] += lim[b]; rows.append((lim[b], a, l, b))
        for k in lim: raw[k] += lim[k]
    tot[a] = S / tok
    print('%s: limits of the loops together %.3f cycles a token; by what limits: %s' % (a, S / tok, ', '.join('%s %.2f' % (k, v / tok) for k, v in why.most_common())))
    print('   each resource alone over everything: %s' % ', '.join('%s %.2f' % (k, v / tok) for k, v in raw.items() if k in ('disp', 'load', 'store', 'alu', 'FP12', 'FP0123')))
print('ratio of the limits Zen 5 to Zen 4: %.2f' % (tot['ZEN5'] / tot['ZEN4']))
v = sum(c for a, c in cnt.items() if C[a][1]); z = sum(c for a, c in cnt.items() if 'ZMM' in C[a][2])
print('%.1f instructions a token: %.0f%% vector or mask, %.0f%% with a 512-bit register; slow forms a token: %s' % (ipt, 100 * v / tok / ipt, 100 * z / tok / ipt, ', '.join('%s %.3f' % (k, sum(c for a, c in cnt.items() if ins[a].startswith(k)) / tok) for k in ('vpgather', 'vpscatter')) + ', vpcompress to memory %.3f' % (sum(c for a, c in cnt.items() if ins[a].startswith('vpcompress') and '[' in ins[a].split(',')[0]) / tok)))
# latencies: the same instructions, their longest latency there and here
L = {a: sum(C[x][0][a][1][3] * c for x, c in cnt.items() if C[x][1]) for a in ('ZEN4', 'ZEN5')}
print('sum of the latencies of vector and mask instructions, Zen 5 to Zen 4: %.2f' % (L['ZEN5'] / L['ZEN4']))
if unmatched: print('no form found:', unmatched.most_common(8))
if len(sys.argv) > 5:
    top = sorted((r for r in rows if r[1] == 'ZEN5'), reverse=True)[:12]
    for s, a, l, b in top: print('  %.2f a token, %s, loop %x-%x (%d bytes), Zen 4 %.2f' % (s / tok, b, l[0], l[1], l[1] - l[0], next(r[0] for r in rows if r[1] == 'ZEN4' and r[2] == l) / tok))
