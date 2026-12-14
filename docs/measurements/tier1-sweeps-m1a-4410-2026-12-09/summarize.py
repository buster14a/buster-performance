#!/usr/bin/env python3
# The record's tables from its files: run from the record's directory.
import lzma, os

def opened(path):
    return lzma.open(path + '.xz', 'rt') if os.path.exists(path + '.xz') else open(path)

def load(path):
    rows, totals, sweeps, counts = {}, None, None, None
    for line in opened(path):
        f = line.rstrip('\n').split('\t')
        if f[0] == 'tier1-function-work':
            d = dict(x.split('=', 1) for x in f[1:])
            rows[d['name']] = d
        elif f[0] == 'tier1-work':
            totals = dict(x.split('=', 1) for x in f[1:])
        elif f[0] == 'tier1-sweeps':
            sweeps = dict(x.split('=', 1) for x in f[1:])
        elif f[0] == 'tier1':
            counts = dict(x.split('=', 1) for x in f[1:] if '=' in x)
    return rows, totals, sweeps, counts

KEYS = ('records', 'spill_stores', 'spill_loads', 'call_stores', 'call_loads', 'rematerializations', 'dropped_definitions', 'edge_moves', 'spill_slots', 'frame_bytes')
for tag, base_path, back_path in (('--tier1 --tier1-sweeps=back (16-byte vectors on by default)', 'function-work-base.txt', 'function-work-back.txt'),
                                  ('--tier1 --tier1-sweeps=back:0-16777215:20 (without the 16-byte vectors)', 'function-work-base.txt', 'function-work-novec.txt'),
                                  ('--tier1 --tier1-passes=-inline --tier1-sweeps=back', 'function-work-noinline-base.txt', 'function-work-noinline-back.txt')):
    b, bt, _, bc = load(base_path)
    s, st, sw, sc = load(back_path)
    print('==', tag)
    parts = [k for k in bt if k not in ('functions', 'uncounted')]
    print(' parts, M:', ', '.join('%s %.1f -> %.1f' % (k, int(bt[k]) / 1e6, int(st[k]) / 1e6) for k in parts))
    print(' sweeps:', ', '.join('%s=%s' % (k, v) for k, v in sw.items() if v != '0'))
    taken = [n for n, d in s.items() if d.get('sweeps') == 'taken']
    other = [n for n, d in s.items() if d.get('sweeps') not in ('taken', None)]
    rows = sum(int(s[n]['rows']) for n in taken)
    emit_base = sum(int(b[n]['emit']) for n in taken)
    emit_back = sum(int(s[n]['emit']) for n in taken)
    select = sum(int(s[n]['select']) for n in taken)
    print(' taken: %d functions, %d rows; emit %d -> %d (%.2fx), a row %d -> %d; select a row %d; records %d -> %d' % (
        len(taken), rows, emit_base, emit_back, emit_base / emit_back, round(emit_base / rows), round(emit_back / rows), round(select / rows),
        sum(int(b[n]['records']) for n in taken), sum(int(s[n]['records']) for n in taken)))
    print(' refused: %d functions, %d rows; emit %d -> %d' % (len(other), sum(int(s[n]['rows']) for n in other), sum(int(b[n]['emit']) for n in other), sum(int(s[n]['emit']) for n in other)))
    every = sum(int(d['rows']) for d in s.values() if d['tier'] == 'tier1')
    print(' every function with Tier 1 code: %d rows; the back half a row %d -> %d' % (every, round(int(bt['back']) / every), round(int(st['back']) / every)))
    print(' report, CFG consumer:', ', '.join('%s=%s' % (k, bc[k]) for k in KEYS))
    print(' report, sweeps:      ', ', '.join('%s=%s' % (k, sc[k]) for k in KEYS))
    for n in sorted(other, key=lambda n: -int(s[n]['emit']))[:4]:
        print('  refused: %s (%s), %s rows, emit %.1f M' % (n, s[n]['sweeps'], s[n]['rows'], int(s[n]['emit']) / 1e6))
    if 'sqlite3VdbeExec' in taken:
        print('  sqlite3VdbeExec: emit %.1f M -> %.1f M, records %s -> %s' % (int(b['sqlite3VdbeExec']['emit']) / 1e6, int(s['sqlite3VdbeExec']['emit']) / 1e6, b['sqlite3VdbeExec']['records'], s['sqlite3VdbeExec']['records']))

for mode in ('base', 'back'):
    totals, sweeps = {}, {}
    for line in opened('function-work-lua-%s.txt' % mode):
        f = line.rstrip('\n').split('\t')
        if len(f) > 1 and f[1] in ('tier1-work', 'tier1-sweeps'):
            into = totals if f[1] == 'tier1-work' else sweeps
            for kv in f[2:]:
                k, v = kv.split('=')
                into[k] = into.get(k, 0) + int(v)
    print('== Lua, %s:' % mode, ', '.join('%s %.1f' % (k, v / 1e6) for k, v in totals.items() if k not in ('functions', 'uncounted')), '|', ', '.join('%s=%d' % (k, v) for k, v in sweeps.items() if v))

print('== the programs: user cycles and instructions, medians, and each build against --tier1')
medians = {}
for line in open('programs.txt'):
    f = line.split(' by ')
    if len(f) == 2 and ': 11 runs, median ' in f[1]:
        build, rest = f[1].split(': 11 runs, median ')
        cycles = int(rest.split(', ')[1].split()[0])
        instructions = int(rest.split(', ')[2].split()[0])
        medians[(f[0], build)] = (cycles, instructions)
for program in ('speedtest1', 'arithmetic', 'calls', 'closures', 'strings', 'tables'):
    base = medians[(program, '--tier1')]
    line = ' %s: --tier1 %.1f M, %.1f M' % (program, base[0] / 1e6, base[1] / 1e6)
    for build in ('--tier1 --tier1-sweeps=back', '--tier1 --tier1-sweeps=back:0-16777215:20', 'clang -O2'):
        m = medians[(program, build)]
        line += '; %s %.1f M (%.3f), %.1f M (%.3f)' % (build, m[0] / 1e6, m[0] / base[0], m[1] / 1e6, m[1] / base[1])
    print(line)
