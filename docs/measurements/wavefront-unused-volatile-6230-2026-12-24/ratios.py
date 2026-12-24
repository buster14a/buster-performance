# ratios.py RAW_DIR: the table of `wf_bench --sweep report` from the raw samples, also of a sweep that wasn't finished.
import os, statistics, sys
PADS = [0, 528, 1056, 1584, 2112, 2640, 3168, 3696]


def cell(path):
    walls = {}
    for line in open(path):
        if line.startswith('sample '):
            f = dict(x.split('=') for x in line.split()[1:])
            if f['state'] == 'self':
                walls.setdefault(f['label'], {}).setdefault(f['copy'], []).append(int(f['wall_ns']))
    copies = {label: [statistics.median(w) for w in by.values()] for label, by in walls.items()}
    mean = {label: statistics.mean(m) for label, m in copies.items()}
    main = (mean['main'] + mean['main-again']) / 2
    mains = copies['main'] + copies['main-again']
    return (mean['head'] + mean['head-again']) / 2 / main, mean['main-again'] / mean['main'], max(mains) / min(mains) - 1


corpora = []
for name in os.listdir(sys.argv[1]):
    corpus = name.split('-', 1)[1].removesuffix('.raw')
    if corpus not in corpora and not corpus.endswith('-again'):
        corpora.append(corpus)
pads = [p for p in PADS if all(os.path.exists(f'{sys.argv[1]}/p{p}-{corpus}.raw') for corpus in corpora)]
print('| corpus | ' + ' | '.join(f'p{p}' for p in pads) + ' | mean | slowest | main again, furthest | main copies\' spread |')
print('| --- |' + ' --- |' * (len(pads) + 4))
for corpus in sorted(corpora, key=['sqlite3', 'shell', 'lua33', 'raddbg'].index):
    cells = [cell(f'{sys.argv[1]}/p{p}-{corpus}.raw') for p in pads]
    ratios = [c[0] for c in cells]
    again = max((c[1] for c in cells), key=lambda r: abs(r - 1))
    print(f'| {corpus} | ' + ' | '.join(f'{r:.4f}' for r in ratios) + f' | **{statistics.mean(ratios):.4f}** | {max(ratios):.4f} | {again:.4f} | {max(c[2] for c in cells):.2%} |')
