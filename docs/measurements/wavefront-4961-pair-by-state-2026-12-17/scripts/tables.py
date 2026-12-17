#!/usr/bin/env python3
# tables.py: the README's tables, from this record's files (run from the record's directory). The recount of #5212's
# receipts is recount/orig_recount.txt (scripts/analyze.py over that record's cold_p*.txt); its per-round medians are
# read from #5212's record, given as the first argument (its directory).
import os
import re
import subprocess
import sys

CORP = ['sqlite', 'shell', 'raddbg', 'radbin', 'lnk', 'lua', 'musl']
NAMES = {'sqlite': '`sqlite3.c`', 'shell': '`shell.c`', 'raddbg': '`raddbg_main.c`', 'radbin': '`radbin_main.c`',
         'lnk': '`lnk.c`', 'lua': 'Lua batch', 'musl': 'musl batch'}
PADS = ['0', '1040', '2096']
zen5 = sys.argv[1]


def ratios(path):
    m = re.search(r'after itself ([0-9.]+), after other ([0-9.]+)', open(path).read())
    return float(m.group(1)), float(m.group(2))


def load(fn):
    d = {}
    for line in open(fn):
        m = re.match(r'(\S+)\s+(\S+)\s+self ([0-9.]+) other ([0-9.]+)', line)
        pad = re.search(r'p(\d+)', m.group(1)).group(1)
        d[(pad, m.group(2))] = (float(m.group(3)), float(m.group(4)))
    return d


def reported(path):
    return float(re.search(r'median ([0-9.]+)', open(path).read()).group(1))


def self_ratio(raw):
    out = subprocess.run(['python3', '-I', 'scripts/analyze.py', raw], capture_output=True, text=True).stdout
    return float(re.search(r'self ([0-9.]+)', out).group(1))


def row(values, digits=4):
    return ', '.join(f'{x:.{digits}f}' for x in values)


rec = load('recount/orig_recount.txt')
old_rebuilt = load('recount/old_recount.txt')
record_reported = {}
for p in PADS:
    text = open(os.path.join(zen5, f'cold_p{p}.txt')).read()
    for c in CORP:
        record_reported[(p, c)] = float(re.search(rf'cand_{c}\s+med=.*?median ([0-9.]+)', text).group(1))

print("### After itself, the state a gate uses (`p0`, `p1040`, `p2096`)\n")
print("| corpus | recount of #5212's receipts (n=3) | new `wf_bench`, #5212's own binaries (n=11) | new `wf_bench`, rebuilt (n=11) | old `wf_bench`'s samples, rebuilt (n=3) |")
print("| --- | --- | --- | --- | --- |")
within_own = 0
within_rebuilt = 0
for c in CORP:
    r = [rec[(p, c)][0] for p in PADS]
    o = [ratios(f'orig/p{p}_{c}.txt')[0] for p in PADS]
    b = [ratios(f'cells/p{p}_{c}.txt')[0] for p in PADS]
    ol = [old_rebuilt[(p, c)][0] for p in PADS]
    within_own += sum(abs(x - y) <= 0.005 for x, y in zip(o, r))
    within_rebuilt += sum(abs(x - y) <= 0.005 for x, y in zip(b, r))
    print(f"| {NAMES[c]} | {row(r)} | {row(o)} | {row(b)} | {row(ol)} |")
print(f"\nWithin 0.5 points of the recount: {within_own} of 21 cells on #5212's own binaries, {within_rebuilt} of 21 rebuilt.\n")

print("### After the other arm\n")
print("| corpus | recount (n=3) | #5212's own binaries (n=11) | rebuilt (n=11) |")
print("| --- | --- | --- | --- |")
for c in CORP:
    r = [rec[(p, c)][1] for p in PADS]
    o = [ratios(f'orig/p{p}_{c}.txt')[1] for p in PADS]
    b = [ratios(f'cells/p{p}_{c}.txt')[1] for p in PADS]
    print(f"| {NAMES[c]} | {row(r)} | {row(o)} | {row(b)} |")

print("\n### What the old `--pair` reports: the per-round median\n")
print("| corpus | #5212's record | old `wf_bench`, rebuilt, this record |")
print("| --- | --- | --- |")
for c in CORP:
    a = [record_reported[(p, c)] for p in PADS]
    b = [reported(f'old/p{p}_{c}.txt') for p in PADS]
    print(f"| {NAMES[c]} | {row(a)} | {row(b)} |")

print("\n### The five cells of #5212's own binaries more than 0.5 points from the recount, run again\n")
print("| cell | recount (n=3) | new, first (n=11) | new, second (n=11) | old `wf_bench`'s after-itself samples (n=3) | new, third (n=11) | old per-round median |")
print("| --- | --- | --- | --- | --- | --- | --- |")
for cell in ['p0_lnk', 'p1040_lnk', 'p1040_radbin', 'p0_lua', 'p0_musl']:
    p = cell.split('_')[0][1:]
    c = cell.split('_')[1]
    print(f"| {NAMES[c]} `p{p}` | {rec[(p, c)][0]:.4f} | {ratios(f'orig/{cell}.txt')[0]:.4f} | "
          f"{ratios(f'recheck/new1_{cell}.txt')[0]:.4f} | {self_ratio(f'recheck/old_{cell}.txt.raw'):.4f} | "
          f"{ratios(f'recheck/new2_{cell}.txt')[0]:.4f} | {reported(f'recheck/old_{cell}.txt'):.4f} |")

print("\n### A/A: one binary (`cand/buster-wf-cc-p0`) under two names, second arm over first, three runs in a row\n")
print("| arms | rounds | `sqlite3.c` after itself | `sqlite3.c` after other | `radbin_main.c` after itself | `radbin_main.c` after other |")
print("| --- | --- | --- | --- | --- | --- |")


def aa(fmt, rounds, label):
    cells = []
    for c in ['sqlite', 'radbin']:
        s = []
        o = []
        for t in (1, 2, 3):
            path = fmt.format(c=c, t=t)
            if os.path.exists(path):
                a, b = ratios(path)
                s.append(a)
                o.append(b)
        cells.append(row(s) if s else '-')
        cells.append(row(o) if o else '-')
    print(f"| {label} | {rounds} | " + ' | '.join(cells) + " |")


aa('aa/{c}_try{t}.txt', 11, 'copies x, y (`aa/`)')
aa('aa_swap/{c}_try{t}.txt', 11, 'y, x (`aa_swap/`)')
aa('aa_same/{c}_try{t}.txt', 11, 'one file x, two labels (`aa_same/`)')
aa('aa2/{c}_try{t}.txt', 11, 'fresh copies p, q, `--reflink=never` (`aa2/`)')
aa('aa31/xy_{c}_try{t}.txt', 31, 'copies x, y (`aa31/xy_*`)')
aa('aa31/pq_{c}_try{t}.txt', 31, 'copies p, q (`aa31/pq_*`)')
aa('aa31/yx_{c}_try{t}.txt', 31, 'y, x (`aa31/yx_*`)')
aa('aa31/xx_{c}_try{t}.txt', 31, 'one file x, two labels (`aa31/xx_*`)')
