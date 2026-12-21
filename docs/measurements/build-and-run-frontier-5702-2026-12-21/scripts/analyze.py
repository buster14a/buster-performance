#!/usr/bin/env python3
# analyze.py RAW.jsonl: medians a point, item and job, then compile + link + run for each scenario (buster#5702).
import collections
import itertools
import json
import statistics
import sys

POINTS = ['wf', 'tape', 'c0', 'c1', 'c2', 'rb', 'rf']
STAGED = ['s0', 's1', 's2']
ORDER = POINTS + STAGED
NAMES = {'wf': '`buster-wf-cc`', 'tape': 'tape', 'c0': '`clang -O0`', 'c1': '`clang -O1`', 'c2': '`clang -O2`', 'rb': 'rung, basic allocator', 'rf': 'rung, fast allocator'}
rows = [json.loads(line) for line in open(sys.argv[1])]
# A job that ran again replaces its earlier rows: for each key, only the rows of its latest run count. The first rows
# (no revision) had the host clang's default -fstack-protector-strong; an LLVM point's compile, and every link and run,
# must be revision 2.
LLVM = {'c0', 'c1', 'c2', 'rb', 'rf'}
latest = {}
for row in rows:
    kind = row['job'].split(':')[0]
    key = (row['workload'], kind, row['item'], row['point'])
    latest[key] = max(latest.get(key, 0), row.get('run_id', 0))
samples = collections.defaultdict(list)
warm = {}
failed = set()
stale = set()
for row in rows:
    kind = row['job'].split(':')[0]
    key = (row['workload'], kind, row['item'], row['point'])
    if row.get('run_id', 0) == latest[key]:
        if row.get('revision', 1) < 2 and (kind != 'compile' or row['point'] in LLVM):
            stale.add(key)
        events = row['events']
        if not events:
            failed.add(key)
        elif row.get('warm_up'):
            warm[key] = events
        else:
            samples[key].append(events)
for key in stale:
    samples.pop(key, None)
    warm.pop(key, None)
# A run's warm-up is recorded before its output is checked: a point whose output differed has a warm-up and no timed
# repetition. Runs count only timed repetitions; a compile slower than 60 s has only its warm-up, which counts.
unverified = {key for key in warm if key[1] == 'run' and not samples.get(key)}


def median(key, field):
    values = samples.get(key, []) or ([warm[key]] if key in warm and key not in unverified else [])
    result = None
    if values:
        if field == 'cycles':
            result = statistics.median((events.get('cycles:u') or 0) + (events.get('cycles:k') or 0) for events in values)
        else:
            result = statistics.median(events.get(field) or 0 for events in values)
    return result


def reps(key):
    return len(samples.get(key, [])) or (1 if key in warm and key not in unverified else 0)


def total(workload, parts, point, field):
    values = [median((workload, kind, item, point), field) for kind, item in parts]
    return None if any(value is None for value in values) else sum(values)


def fmt(value, scale, digits):
    return '' if value is None else f'{value / scale:,.{digits}f}'


SCENARIOS = [
    ('SQLite CLI, `bench.sql`', 'sqlite', [('compile', 'sqlite3'), ('compile', 'shell')], [('run', 'bench')]),
    ('SQLite `speedtest1 --size 5`', 'sqlite', [('compile', 'sqlite3'), ('compile', 'speedtest1')], [('run', 'st5')]),
    ('SQLite `speedtest1 --size 25`', 'sqlite', [('compile', 'sqlite3'), ('compile', 'speedtest1')], [('run', 'st25')]),
    ('SQLite `speedtest1 --size 100`', 'sqlite', [('compile', 'sqlite3'), ('compile', 'speedtest1')], [('run', 'st100')]),
    ('Lua, five scripts', 'lua', [('compile', 'perproc')], [('run', name) for name in ['arithmetic', 'calls', 'closures', 'strings', 'tables']]),
    ('c-testsuite, every program run', 'ctest', [('compile', 'perproc')], [('run', 'suite')]),
    ('RAD, five units, tests 2 to 6', 'rad', [('compile', name) for name in ['metagen', 'raddbg_server', 'radbin', 'radlink', 'raddbg']], [('run', name) for name in ['t2', 't3', 't4', 't5', 't6']]),
]
BATCH = {'lua': 'batch', 'ctest': 'batch'}
summary = {}


def variants(workload, compile_parts):
    result = [(point, point, compile_parts, NAMES[point] + (', a process a unit' if workload in BATCH and point in ('wf', 'tape') else '')) for point in POINTS]
    if workload in BATCH:
        batch = [('compile', BATCH[workload])]
        result[2:2] = [('wf/1', 'wf', batch, NAMES['wf'] + ', one process'), ('tape/1', 'tape', batch, 'tape, one process')]
    return result


print('## Compile, link and run, by scenario\n')
print('Each row is one build followed by one run. `frontier`: no other row both builds and runs faster.\n')
for title, workload, compile_parts, run_parts in SCENARIOS:
    print(f'### {title}\n')
    print('| point | compile, ms | link, ms | run, ms | total, ms | compile share | compile + link share | frontier | compile M cycles (user + kernel) | run M cycles | run M instructions | total M cycles |')
    print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | :---: | ---: | ---: | ---: | ---: |')
    summary[title] = {}
    table = []
    for label, point, parts, name in variants(workload, compile_parts):
        compile_ms = total(workload, parts, point, 'duration_time')
        link_ms = median((workload, 'link', 'all', point), 'duration_time')
        run_ms = total(workload, run_parts, point, 'duration_time')
        compile_cycles = total(workload, parts, point, 'cycles')
        link_cycles = median((workload, 'link', 'all', point), 'cycles')
        run_cycles = total(workload, run_parts, point, 'cycles')
        run_insns = total(workload, run_parts, point, 'instructions:u')
        table.append((label, point, name, compile_ms, link_ms, run_ms, compile_cycles, link_cycles, run_cycles, run_insns))
    complete = [line for line in table if None not in (line[3], line[4], line[5])]
    for label, point, name, compile_ms, link_ms, run_ms, compile_cycles, link_cycles, run_cycles, run_insns in table:
        if None in (compile_ms, link_ms, run_ms):
            print(f'| {name} | {fmt(compile_ms, 1e6, 2)} | {fmt(link_ms, 1e6, 2)} | {fmt(run_ms, 1e6, 2)} | | | | | {fmt(compile_cycles, 1e6, 1)} | {fmt(run_cycles, 1e6, 1)} | {fmt(run_insns, 1e6, 1)} | |')
        else:
            build_ms = compile_ms + link_ms
            all_ms = build_ms + run_ms
            all_cycles = compile_cycles + link_cycles + run_cycles
            dominated = any(other[3] + other[4] < build_ms and other[5] < run_ms for other in complete)
            print(f'| {name} | {fmt(compile_ms, 1e6, 2)} | {fmt(link_ms, 1e6, 2)} | {fmt(run_ms, 1e6, 2)} | {fmt(all_ms, 1e6, 2)} | {compile_ms / all_ms * 100:.1f}% | {build_ms / all_ms * 100:.1f}% | {"" if dominated else "yes"} | {fmt(compile_cycles, 1e6, 1)} | {fmt(run_cycles, 1e6, 1)} | {fmt(run_insns, 1e6, 1)} | {fmt(all_cycles, 1e6, 1)} |')
            summary[title][label] = {'point': point, 'name': name, 'compile_ms': compile_ms / 1e6, 'link_ms': link_ms / 1e6, 'run_ms': run_ms / 1e6, 'total_ms': all_ms / 1e6, 'compile_share': compile_ms / all_ms, 'build_share': build_ms / all_ms, 'frontier': not dominated, 'compile_cycles': compile_cycles, 'link_cycles': link_cycles, 'run_cycles': run_cycles, 'run_insns': run_insns, 'total_cycles': all_cycles}
    print()

print('## The four predictions\n')
print('| scenario | 1: wavefront compile share (compile + link; one process) | 2: wavefront run, ms; tape total / wavefront total; wavefront run at break-even | 3: share of the wavefront-to-`-O2` run cycles the basic rung closes (fast rung) | 4: `-O1` / `-O2` run cycles |')
print('| --- | ---: | ---: | ---: | ---: |')
verdicts = {}
for title, by in summary.items():
    cells = []
    wf = by.get('wf')
    one = by.get('wf/1')
    if wf:
        text = f'{wf["compile_share"] * 100:.1f}% ({wf["build_share"] * 100:.1f}%)'
        if one:
            text += f'; {one["compile_share"] * 100:.1f}%'
        cells.append(text)
    else:
        cells.append('')
    tape = by.get('tape')
    if wf and tape:
        ratio = tape['run_ms'] / wf['run_ms']
        build_gap = (tape['compile_ms'] + tape['link_ms']) - (wf['compile_ms'] + wf['link_ms'])
        even = f'{build_gap / (1 - ratio):.1f} ms' if ratio < 1 and build_gap > 0 else ('tape always' if ratio < 1 else 'wavefront always')
        cells.append(f'{wf["run_ms"]:,.1f}; {tape["total_ms"] / wf["total_ms"]:.3f}; {even}')
    else:
        cells.append('')
    c2 = by.get('c2')
    if wf and c2 and by.get('rb'):
        gap = wf['run_cycles'] - c2['run_cycles']
        fast = f' ({(wf["run_cycles"] - by["rf"]["run_cycles"]) / gap * 100:.0f}%)' if by.get('rf') else ''
        cells.append(f'{(wf["run_cycles"] - by["rb"]["run_cycles"]) / gap * 100:.0f}%{fast}')
    else:
        cells.append('')
    cells.append(f'{by["c1"]["run_cycles"] / c2["run_cycles"]:.3f}' if c2 and by.get('c1') else '')
    print(f'| {title} | ' + ' | '.join(cells) + ' |')
    verdicts[title] = {
        'p1_compile_share': wf['compile_share'] if wf else None,
        'p1_compile_share_one_process': one['compile_share'] if one else None,
        'p2_wf_run_ms': wf['run_ms'] if wf else None,
        'p2_tape_lower_total': (tape['total_ms'] < wf['total_ms']) if wf and tape else None,
        'p3_basic_closes': ((wf['run_cycles'] - by['rb']['run_cycles']) / (wf['run_cycles'] - c2['run_cycles'])) if wf and c2 and by.get('rb') else None,
        'p3_fast_closes': ((wf['run_cycles'] - by['rf']['run_cycles']) / (wf['run_cycles'] - c2['run_cycles'])) if wf and c2 and by.get('rf') else None,
        'p4_o1_over_o2': (by['c1']['run_cycles'] / c2['run_cycles']) if c2 and by.get('c1') else None,
    }
print()

print('## The predictions, item by item (run cycles)\n')
print('| workload | run | wavefront run, ms | basic rung closes (fast rung) | `-O1` / `-O2` | wavefront / `-O2` | tape / `-O2` | `-O0` / `-O2` |')
print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |')
for title, workload, compile_parts, run_parts in SCENARIOS:
    for kind, item in run_parts:
        cycles = {point: median((workload, kind, item, point), 'cycles') for point in POINTS}
        wf_ms = median((workload, kind, item, 'wf'), 'duration_time')
        if cycles['wf'] and cycles['c2']:
            gap = cycles['wf'] - cycles['c2']
            basic = f'{(cycles["wf"] - cycles["rb"]) / gap * 100:.0f}%' if cycles['rb'] else ''
            fast = f' ({(cycles["wf"] - cycles["rf"]) / gap * 100:.0f}%)' if cycles['rf'] else ''
            ratio = lambda point: f'{cycles[point] / cycles["c2"]:.3f}' if cycles[point] else ''
            print(f'| {workload} | {item} | {fmt(wf_ms, 1e6, 1)} | {basic}{fast} | {ratio("c1")} | {ratio("wf")} | {ratio("tape")} | {ratio("c0")} |')
print()

print('## Break-even, every pair of points\n')
print('A row point builds faster than a column point, which runs faster: the cell is how many runs of the scenario make their totals equal. `-`: the row point is no slower to run, so the column point never catches up; blank: the column point builds faster.\n')
for title, by in summary.items():
    labels = list(by)
    print(f'### {title}\n')
    print('| builds faster \\ runs faster | ' + ' | '.join(by[label]['name'] for label in labels) + ' |')
    print('| --- |' + ' ---: |' * len(labels))
    for row_label in labels:
        a = by[row_label]
        cells = []
        for column_label in labels:
            b = by[column_label]
            build_gap = (b['compile_ms'] + b['link_ms']) - (a['compile_ms'] + a['link_ms'])
            run_gap = a['run_ms'] - b['run_ms']
            if row_label == column_label or build_gap <= 0:
                cells.append('')
            elif run_gap <= 0:
                cells.append('-')
            else:
                runs = build_gap / run_gap
                cells.append(f'{runs:,.1f}' if runs < 100 else f'{runs:,.0f}')
        print(f'| {a["name"]} | ' + ' | '.join(cells) + ' |')
    print()

print('## Compile time: the host clang against CI\'s staged clang\n')
print('Every LLVM point uses the host\'s clang 23.1.1 (with `-fno-stack-protector`), whose `opt` and `llc` make the rungs; CI\'s staged clang 23.1.4 has neither. The staged clang was timed on the same compile lists as a control.\n')
print('| workload | compile | host `-O0`, ms | staged `-O0`, ms | host / staged | host `-O1` | staged `-O1` | host / staged | host `-O2` | staged `-O2` | host / staged |')
print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
control = {}
for workload, item in sorted({(key[0], key[2]) for key in set(samples) | set(warm) if key[1] == 'compile' and key[3] in STAGED}):
    cells = []
    for level in '012':
        host = median((workload, 'compile', item, 'c' + level), 'duration_time')
        staged = median((workload, 'compile', item, 's' + level), 'duration_time')
        cells += [fmt(host, 1e6, 1), fmt(staged, 1e6, 1), f'{host / staged:.3f}' if host and staged else '']
        if host and staged:
            control[f'{workload} {item} -O{level}'] = host / staged
    print(f'| {workload} | {item} | ' + ' | '.join(cells) + ' |')
if control:
    print(f'\nGeometric mean host / staged: {statistics.geometric_mean(control.values()):.3f} over {len(control)} compiles.')
print()

print('## Every measurement (medians; `n` timed repetitions after one warm-up)\n')
print('| workload | job | item | point | n | wall, ms | user M cycles | kernel M cycles | M instructions | K branch misses | page faults |')
print('| --- | --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
keys = sorted((set(samples) | set(warm)) - unverified, key=lambda key: (key[0], ['compile', 'link', 'run'].index(key[1]), key[2], ORDER.index(key[3])))
for key in keys:
    print(f'| {key[0]} | {key[1]} | {key[2]} | {key[3]} | {reps(key)} | {fmt(median(key, "duration_time"), 1e6, 3)} | {fmt(median(key, "cycles:u"), 1e6, 2)} | {fmt(median(key, "cycles:k"), 1e6, 2)} | {fmt(median(key, "instructions:u"), 1e6, 2)} | {fmt(median(key, "branch-misses:u"), 1e3, 1)} | {fmt(median(key, "page-faults"), 1, 0)} |')
if stale:
    print('\nNot yet measured again without the stack protector: ' + ', '.join(' '.join(key) for key in sorted(stale)))
if unverified:
    print('\nRun output differs from `clang -O0`\'s (warm-up only, not counted): ' + ', '.join(' '.join(key) for key in sorted(unverified)))
if failed:
    print('\nFailed: ' + ', '.join(' '.join(key) for key in sorted(failed)))
json.dump({'scenarios': summary, 'predictions': verdicts, 'staged_control': control, 'stale': sorted(' '.join(key) for key in stale), 'unverified': sorted(' '.join(key) for key in unverified), 'failed': sorted(' '.join(key) for key in failed)}, open(sys.argv[1] + '.summary.json', 'w'), indent=1)
