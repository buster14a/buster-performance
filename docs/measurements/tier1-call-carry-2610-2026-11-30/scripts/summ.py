#!/usr/bin/env python3
# summ.py BASE_DIR HEAD_DIR [FUNCTION...]: per-workload totals by origin class, and per-function deltas of transport.
import sys, gzip, collections, os
WORK = ['speedtest1', 'tables', 'arithmetic', 'calls', 'strings', 'closures']
CLASSES = {'CR': 'CR', 'SL': 'SL', 'edge': 'ehxTtUu', 'p': 'p', 'r': 'r', 'a': 'a', 'j': 'j', 'n': 'n', 'f': 'f'}
def load(d, w):
    p = os.path.join(d, 'cap-' + w, 'totals.tsv')
    if not os.path.exists(p): return None
    total = 0; unmatched = None; per = collections.defaultdict(lambda: collections.Counter())
    for line in open(p):
        f = line.rstrip('\n').split('\t')
        if f[0] == '#total': total = int(f[1])
        elif f[0] == '#check' and f[1] == 'unmatched': unmatched = int(f[2])
        elif f[0].startswith('#'): continue
        else: per[f[0]][f[1]] += int(f[3])
    return total, unmatched, per
def classes(c):
    out = {}
    for k, letters in CLASSES.items(): out[k] = sum(c[l] for l in letters)
    out['other'] = sum(v for l, v in c.items() if not any(l in ls for ls in CLASSES.values()))
    return out
base, head = sys.argv[1], sys.argv[2]; funcs = sys.argv[3:]
for w in WORK:
    b = load(base, w); h = load(head, w)
    if b is None or h is None: continue
    bt = collections.Counter(); ht = collections.Counter()
    for f, c in b[2].items(): bt.update(c)
    for f, c in h[2].items(): ht.update(c)
    bc, hc = classes(bt), classes(ht)
    print(f"{w}: total {b[0]:,} -> {h[0]:,} ({h[0]-b[0]:+,}) unmatched {b[1]}/{h[1]}")
    print("   " + "  ".join(f"{k} {hc[k]-bc[k]:+,}" for k in bc))
    # per function transport (CR + SL + edge + p) deltas
    deltas = []
    for f in set(b[2]) | set(h[2]):
        cb = classes(b[2].get(f, collections.Counter())); ch = classes(h[2].get(f, collections.Counter()))
        tb = sum(b[2].get(f, {}).values()); th = sum(h[2].get(f, {}).values())
        deltas.append((th - tb, f, {k: ch[k] - cb[k] for k in cb}, tb, th))
    deltas.sort()
    for d in deltas[:6] + deltas[-6:]:
        if d[0] != 0: print(f"   {d[1]:40s} {d[3]:>13,} -> {d[4]:>13,} {d[0]:+,}  " + " ".join(f"{k}{v:+,}" for k, v in d[2].items() if v))
    for f in funcs:
        cb = b[2].get(f); ch = h[2].get(f)
        if cb is None and ch is None: continue
        cb = cb or collections.Counter(); ch = ch or collections.Counter()
        print(f"   [{f}] total {sum(cb.values()):,} -> {sum(ch.values()):,}; " + " ".join(f"{k}:{classes(cb)[k]:,}->{classes(ch)[k]:,}" for k in classes(cb)))
