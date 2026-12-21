#!/usr/bin/env python3
# Next-token-class predictability of function-body tokens, from a clang token dump.
# Usage: python3 -I census.py kinds.txt      (one token a line: KIND, or "identifier 'NAME'")
# Counts only; every predictor is a model, not Zen 5's.
import sys, math, zlib
from collections import defaultdict, Counter

rows = [l.split() for l in open(sys.argv[1]) if l.strip()]
kinds = [r[0] for r in rows]
names = [r[1] if len(r) > 1 else '' for r in rows]
N = len(kinds)

ALU = {'plus','minus','pipe','caret','percent','slash','lessless','greatergreater'}
CMP = {'equalequal','exclaimequal','less','greater','lessequal','greaterequal'}
OPA = {'plusequal','minusequal','starequal','slashequal','percentequal','ampequal','pipeequal','caretequal','lesslessequal','greatergreaterequal'}
TYPEKW = {'int','char','void','unsigned','signed','long','short','double','float','const','volatile','static','register','extern','inline','typedef','_Bool','__int128','restrict','auto','_Noreturn','__attribute','__extension__','__inline','__restrict','_Alignas'}

def cls(k):
    if k in ALU: return 'ALU'
    if k in CMP: return 'CMP'
    if k in OPA: return 'OPA'
    if k in TYPEKW: return 'TYPEKW'
    if k in ('struct','union','enum'): return 'SUE'
    if k in ('arrow','period'): return 'MEMBER'
    if k in ('ampamp','pipepipe'): return 'LOGIC'
    if k in ('exclaim','tilde'): return 'UNARY'
    if k in ('plusplus','minusminus'): return 'INCDEC'
    if k in ('string_literal','char_constant','wide_string_literal','utf8_string_literal'): return 'LIT'
    return k

# A function body opens at a '{' at depth 0 that follows ')'.
body = [False] * N
depth = 0; infn = False; prev = ''; nfn = 0
for i, k in enumerate(kinds):
    if k == 'l_brace':
        if depth == 0 and prev == 'r_paren':
            infn = True; nfn += 1
        depth += 1
        if infn: body[i] = True
    elif k == 'r_brace':
        if infn: body[i] = True
        depth -= 1
        if depth == 0: infn = False
    else:
        body[i] = infn
    prev = k
nb = sum(body)
print(f"tokens {N} body {nb} functions {nfn}")

def numbered(seq):
    ids = {}
    return [ids.setdefault(x, len(ids)) for x in seq], len(ids)

def static_and_ppm(seq, name):
    s, alphabet = numbered(seq)
    print(f"== {name}: alphabet {alphabet}")
    for k in (0, 1, 2, 3, 4, 6, 8):
        ctx = defaultdict(Counter)
        for i in range(N):
            if body[i]: ctx[tuple(s[max(0, i - k):i])][s[i]] += 1
        H = 0.0; hit = 0
        for c in ctx.values():
            t = sum(c.values()); hit += max(c.values())
            for v in c.values(): H -= v * math.log2(v / t)
        print(f" in-sample, {k} previous tokens: H={H/nb:.3f} bits/token  best-guess miss={1-hit/nb:.3f}/token  contexts={len(ctx)}")
    for K in (2, 4, 8, 16):
        tabs = [defaultdict(Counter) for _ in range(K + 1)]
        err = 0
        for i in range(N):
            x = s[i]
            if body[i]:
                pred = None
                for k in range(min(K, i), -1, -1):
                    c = tabs[k].get(tuple(s[i - k:i]))
                    if c:
                        pred = c.most_common(1)[0][0]; break
                if pred != x: err += 1
            for k in range(0, min(K, i) + 1):
                tabs[k][tuple(s[i - k:i])][x] += 1
        print(f" one pass, longest match up to {K} tokens, unbounded: miss={err/nb:.3f}/token ({err})")

HL = [0, 1, 2, 3, 4, 6, 8, 12, 16]

def lookup_update(tables, per, key_hist, x, salt):
    # Tagged tables with geometric history lengths; the longest hit predicts; a miss allocates one longer entry.
    prov = -1; pred = None; idxs = []
    for t, h in enumerate(HL):
        hv = hash((salt,) + tuple(key_hist[-h:] if h else ()))
        idx = hv % per; tag = (hv >> 20) & 0xfff
        idxs.append((idx, tag)); e = tables[t].get(idx)
        if e and e[0] == tag: prov = t; pred = e[1]
    miss = pred != x
    if miss:
        if prov >= 0:
            e = tables[prov][idxs[prov][0]]
            if e[2] > 0: e[2] -= 1
            else: e[1] = x
        for t in range(prov + 1, len(HL)):
            idx, tag = idxs[t]; e = tables[t].get(idx)
            if e is None or e[3] == 0:
                tables[t][idx] = [tag, x, 0, 0]; break
            e[3] -= 1
    elif prov >= 0:
        e = tables[prov][idxs[prov][0]]
        if e[2] < 3: e[2] += 1
        if e[3] < 3: e[3] += 1
    return miss

def tagged(target, hist_sym, per, label, pops=None, by_prev=None):
    T = [dict() for _ in HL]; R = [dict() for _ in HL]
    e1 = 0; e2 = 0; hist = []
    for i in range(N):
        if body[i]:
            m = lookup_update(T, per, hist, target[i], 0)
            if m: e1 += 1
            if by_prev is not None:
                by_prev[0][classes[i - 1]] += 1
                if m: by_prev[1][classes[i - 1]] += 1
            if pops is not None and pops[i] is not None:
                if lookup_update(R, per, hist + [hist_sym[i]], pops[i], 1): e2 += 1
        hist.append(hist_sym[i])
        if len(hist) > 32: del hist[:16]
    line = f" tagged tables {len(HL)}x{per}, {label}: next-class miss={e1/nb:.3f}/token ({e1})"
    if pops is not None: line += f"  reduce-count miss={e2/nb:.3f}/token ({e2})  sum={(e1+e2)/nb:.3f}/token ({e1+e2})"
    print(line)

static_and_ppm(kinds, 'exact clang kind')
classes = [cls(k) for k in kinds]
static_and_ppm(classes, 'merged class')

exact, _ = numbered(kinds)
print("== capacity-limited model, exact clang kind")
for per in (256, 512, 1024, 4096, 16384): tagged(exact, exact, per, "kind history")

tgt, _ = numbered(classes)
print("== capacity-limited model, merged class")
for per in (256, 512, 1024, 4096, 16384): tagged(tgt, tgt, per, "class history")

seen = Counter(); missed = Counter()
tagged(tgt, tgt, 1024, "class history (breakdown below)", by_prev=(seen, missed))
print(" misses by previous class: count, rate, share of body tokens")
for k, v in missed.most_common(12): print(f"   after {k:16s} {v:7d}  rate {v/seen[k]:.3f}  share {seen[k]/nb:.3f}")

print("== semantic noise: a bit fixed per identifier name joins the history (not the target)")
for p in (0.5, 0.2):
    h = []
    for i in range(N):
        if kinds[i] == 'identifier':
            bit = 1 if (zlib.crc32(names[i].encode()) % 1000) < p * 1000 else 0
            h.append(tgt[i] * 2 + 1000 * bit + 7)
        else:
            h.append(tgt[i])
    for per in (512, 1024, 4096): tagged(tgt, h, per, f"class history + name bit p={p}")

# Operator-precedence walk: how many reductions each infix operator or closer triggers (capped at 3).
PREC = {'equal':2,'OPA':2,'question':3,'colon':3,'pipepipe':4,'ampamp':5,'pipe':6,'caret':7,'amp':8,'equalequal':9,'exclaimequal':9,
        'less':10,'greater':10,'lessequal':10,'greaterequal':10,'lessless':11,'greatergreater':11,'plus':12,'minus':12,'star':13,'slash':13,'percent':13}
RIGHT = {'equal','OPA','question','colon'}
ATOMS = {'identifier','numeric_constant','string_literal','char_constant','sizeof'}
pops = [None] * N
stack = []; after = False
for i, k in enumerate(kinds):
    if not body[i]:
        stack = []; after = False; continue
    kk = 'OPA' if k in OPA else k
    if k in ATOMS: after = True
    elif k in ('l_paren', 'l_square'): stack.append(0); after = False
    elif (k in ('comma', 'colon') and after) or k in ('r_paren', 'r_square', 'semi'):
        n = 0
        if k in ('comma', 'colon'):
            while stack and stack[-1] > (1 if k == 'comma' else 3): stack.pop(); n += 1
            after = False
        else:
            while stack and stack[-1] != 0: stack.pop(); n += 1
            if k != 'semi' and stack: stack.pop()
            after = (k != 'semi')
            if k == 'semi': stack = []
        pops[i] = min(n, 3)
    elif k in ('l_brace', 'r_brace'): stack = []; after = False
    elif after and kk in PREC:
        P = PREC[kk]; n = 0
        while stack and stack[-1] != 0 and (stack[-1] > P if kk in RIGHT else stack[-1] >= P): stack.pop(); n += 1
        stack.append(P); pops[i] = min(n, 3); after = False
    elif k in ('plusplus', 'minusminus', 'arrow', 'period'): pass
    elif k != 'identifier': after = False
npts = sum(1 for p in pops if p is not None)
print(f"== reductions: {npts} reduce points ({npts/nb:.3f}/body token), counts {sorted(Counter(p for p in pops if p is not None).items())}")
for per in (512, 1024, 4096): tagged(tgt, tgt, per, "class history", pops=pops)
