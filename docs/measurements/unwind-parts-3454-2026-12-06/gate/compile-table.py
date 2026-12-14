#!/usr/bin/env python3
# compile-table.py DIR BASE HEAD: compile.sh's runs: the backend chain's median cycles per typed entry and -c -g of
# sqlite3.c's user cycles and instructions (median and range over the rounds), and each tier's object hashes.
import re, statistics, glob, sys
d, base, head = sys.argv[1], sys.argv[2], sys.argv[3]
rounds = len(glob.glob(f'{d}/compile-{base}-tier0-*.csv'))
print(f'| Run | {base} | {head} | {head}/{base} |\n| --- | ---: | ---: | ---: |')
for way in ('vector', 'published'):
    for f in (256, 4096):
        m = {}
        for v in (base, head):
            xs = [float(re.search(r'%s CFI: .*?; ([0-9.]+) cycles/entry' % way, open(f'{d}/chain-{v}-{way}-{f}-{r}.txt').read()).group(1)) for r in range(rounds)]
            m[v] = (statistics.median(xs), min(xs), max(xs))
        print(f'| chain, {way} CFI, {f} functions: cycles/entry | {m[base][0]:.3f} ({m[base][1]:.3f}-{m[base][2]:.3f}) | {m[head][0]:.3f} ({m[head][1]:.3f}-{m[head][2]:.3f}) | {m[head][0] / m[base][0]:.3f} |')
for mode in ('tier0', 'tier1'):
    for i, name in ((0, 'cycles'), (1, 'instructions')):
        m = {}
        for v in (base, head):
            xs = []
            for r in range(rounds):
                lines = [l for l in open(f'{d}/compile-{v}-{mode}-{r}.csv') if ',' in l and not l.startswith('#')]
                xs.append(float(lines[i].split(',')[0]) / 1e6)
            m[v] = (statistics.median(xs), min(xs), max(xs))
        print(f'| `-c -g` `sqlite3.c`, {mode}: user {name}, millions | {m[base][0]:,.1f} ({m[base][1]:,.1f}-{m[base][2]:,.1f}) | {m[head][0]:,.1f} ({m[head][1]:,.1f}-{m[head][2]:,.1f}) | {m[head][0] / m[base][0]:.4f} |')
print()
for mode in ('tier0', 'tier1'):
    hashes = sorted({open(p).read().strip() for p in glob.glob(f'{d}/object-*-{mode}-*.sha256')})
    print(f'`sqlite3.o`, {mode}, every run of both: ' + ', '.join(f'`{h}`' for h in hashes))
