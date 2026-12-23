# The expected cost of -g on sqlite3.c, from the counts of this record, the prices of earlier ones and estimates.
# Everything the design document says about cost is printed here; nothing is added by hand.
#   python3 -I budget.py      after the other scripts have written ../results
import os
import re

# Measured on the 9700X, whole-core cycles of a cold compile, process exit included (wavefront-5673-kernel-floor-2026-12-21):
# the object written over an existing file (README.md, `sqlite3.c` today) and into a new one (census-cold-new.md: 44,943 + 4,720 K).
EXISTING, NEW = 48.500, 49.663
TOKENS = 0.671739  # M, post-preprocessing (#5221); alone the engine runs 153.2 instructions and 0.954 mispredicts a token at IPC 2.30 (wavefront-5268-eight-workers-2026-12-21)
# Prices of the same record: a byte through a new shared mapping of an existing tmpfs file (197,393 cycles a MiB); a byte of
# a new object's writev inside a compile; a 2 MiB page inside a compile (492 K for 5 pages, 633 K for 5).
WRITE_EXISTING, WRITE_NEW = 197393 / 2**20, (0.66, 0.73)
PAGE = (0.492 / 5, 0.633 / 5)
MISPREDICT = (25.6, 35.0)
FAST, SLOW_VECTOR, SLOW_OTHER = 3.2, 2.6, 2.3  # instructions a cycle at the cheap end, and at the dear end for vector code and for the rest

# Counted by this record: read from ../results, so that a new run changes the budget
RESULTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'results')


def counted(name):
    """The numbers of one configuration of rows.py: M instructions by kernel, and its other counts."""
    with open(os.path.join(RESULTS, 'rows-%s.txt' % name)) as f:
        text = f.read()
    kernels = {k: int(n) / 1e6 for k, n in re.findall(r'^([a-z ]+?)\s+(\d+) instructions$', text, re.M)}
    numbers = {k: int(re.search(pattern, text).group(1)) for k, pattern in (('rows', r'rows (\d+), lookup'), ('rounds', r'lookup rounds (\d+)'), ('vectors', r'for (\d+) vectors'), ('alone', r'written alone (\d+)'),
                                                                          ('bytes', r'program bytes (\d+)'), ('candidates', r'unchanged line (\d+)'))}
    return kernels, numbers


(design, sizes), (wide, wide_sizes), (folded, folded_sizes) = (counted(n) for n in ('design', 'wide-windows', 'folded-reads'))
with open(os.path.join(RESULTS, 'entries.txt')) as f:
    text = f.read()
ENTRIES = int(re.search(r'^(\d+) instructions for', text, re.M).group(1)) / 1e6
info, lists, list_offsets, ranges, range_offsets = (int(n) for n in re.search(r'entries (\d+), location lists (\d+) and (\d+) of offsets, ranges (\d+) and (\d+)', text).groups())
with open(os.path.join(RESULTS, 'census.txt')) as f:
    types, globals_ = (int(n) for n in re.search(r"in the design's forms: types (\d+) bytes, globals and labels (\d+)", f.read()).groups())

BYTES = {
    'line table': sizes['bytes'], 'functions, scopes, parameters, locals': info, 'location lists': lists + list_offsets, 'range lists': ranges + range_offsets, 'types': types, 'globals and labels': globals_,
    'an address for each global and label': 8 * (216 + 161), 'relocations': 24 * (9 + 216 + 161), 'headers, abbreviations, address ranges, file names (estimated)': 1500,
}
SOURCE_LINES = 9507037 / 64 / 1e6  # M cache lines of source


def cycles(instructions, mispredicts, slow, extra=(0.0, 0.0)):
    """Low and high M cycles of (low, high) M instructions and K mispredicts."""
    return (instructions[0] / FAST + mispredicts[0] * MISPREDICT[0] / 1e3 + extra[0], instructions[1] / slow + mispredicts[1] * MISPREDICT[1] / 1e3 + extra[1])


line_table = design['all']
rows = [  # stage, M instructions, counted?, K mispredicts, M cycles
    ('Positions: LEX, INTERN, PP', (0.3, 0.5), False, (0, 3), SLOW_OTHER, (0.17, 0.25)),  # plus 168 K cache lines moved between L1 and L2
    ('A position for every micro-op: FUNC_BODY', (1.1, 1.5), False, (0, 3), SLOW_OTHER, (0.0, 0.2)),  # plus the larger hot code in L1I
    ('Line table: ENCODE and a new stage', (line_table, line_table), True, (4, 6), SLOW_VECTOR, (0.0, 0.0)),
    ('Entries, scopes and locations: new stage', (ENTRIES, ENTRIES), True, (1, 2), SLOW_VECTOR, (0.0, 0.0)),
    ('Recording variables and types, writing types', (0.8, 1.4), False, (6, 12), SLOW_OTHER, (0.0, 0.0)),
]
total_i, total_m, total_c = [0.0, 0.0], [0, 0], [0.0, 0.0]
print('| What `-g` adds, by stage | M instructions | A token | K mispredicts | M cycles |\n| --- | ---: | ---: | ---: | ---: |')
span = lambda lo, hi, f: (f % lo) if (f % lo) == (f % hi) else '%s–%s' % (f % lo, f % hi)
for name, ins, counted, misp, slow, extra in rows:
    c = cycles(ins, misp, slow, extra)
    for k in (0, 1):
        total_i[k], total_m[k], total_c[k] = total_i[k] + ins[k], total_m[k] + misp[k], total_c[k] + c[k]
    print('| %s | %s | %s | %d–%d | %.2f–%.2f |' % (name, '%.2f **counted**' % ins[0] if counted else span(*ins, '%.1f'), span(ins[0] / TOKENS, ins[1] / TOKENS, '%.1f'), *misp, *c))
total_c[0], total_c[1] = total_c[0] + PAGE[0], total_c[1] + 2 * PAGE[1]
print('| One or two 2 MiB pages, %.0f–%.0f K each inside compiles | | | | %.2f–%.2f |' % (PAGE[0] * 1e3, PAGE[1] * 1e3, PAGE[0], 2 * PAGE[1]))
print('| **Everything but the write** | **%s** | **%s** | **%d–%d** | **%.2f–%.2f** |' % (span(*total_i, '%.2f'), span(total_i[0] / TOKENS, total_i[1] / TOKENS, '%.1f'), *total_m, *total_c))

size = sum(BYTES.values()) / 1e6
print('\nsections: %.3f MB: %s' % (size, ', '.join('%s %d' % b for b in BYTES.items())))
clock = (FAST + SLOW_VECTOR) / 2  # what an instruction saved in vector code is worth
miss = sum(MISPREDICT) / 2 / 1e6  # M cycles a mispredict
savings = {  # over an existing object, into a new one
    'newlines just ahead of the lexer: each cache line of source enters L1 once (estimated)': (SOURCE_LINES * 0.7,) * 2,
    'windows of 32 blocks (counted: %.0f K instructions more, %d repeated lookups fewer)' % ((wide['all'] - design['all']) * 1e3, sizes['rounds'] - wide_sizes['rounds']):
        ((sizes['rounds'] - wide_sizes['rounds']) * miss - (wide['all'] - design['all']) / clock,) * 2,
    'types named in two bytes, not four (estimated)': (2 * 20406 / 1e6 * WRITE_EXISTING, 2 * 20406 / 1e6 * sum(WRITE_NEW) / 2),
}
saved = [sum(v[k] for v in savings.values()) for k in (0, 1)]
fewer = (design['all'] - folded['all']) / clock - ((folded_sizes['rounds'] - folded_sizes['vectors']) - (sizes['rounds'] - sizes['vectors']) + folded_sizes['alone'] - sizes['alone']) * miss
fewer_bytes = (sizes['bytes'] - folded_sizes['bytes']) / 1e6
trade = (fewer + fewer_bytes * WRITE_EXISTING, fewer + fewer_bytes * sum(WRITE_NEW) / 2)
print('\nsavings that lose nothing, M cycles over an existing object / into a new one')
for name, v in savings.items():
    print('  %.3f / %.3f  %s' % (*v, name))
print('  %.3f / %.3f  together' % tuple(saved))
print('the trade, plain reads of locals without their own rows: %.3f / %.3f, %.0f%% of the rows, %.0f KB' % (*trade, 100 * (1 - folded_sizes['rows'] / sizes['rows']), fewer_bytes * 1e3))
print('\n| | Write, %.2f MB | Total, M cycles | Middle | After the savings | With the trade too |\n| --- | --- | --- | ---: | ---: | ---: |' % size)
for name, base, price, k in (('Existing object', EXISTING, (WRITE_EXISTING, WRITE_EXISTING), 0), ('New object', NEW, WRITE_NEW, 1)):
    lo, hi = total_c[0] + size * price[0], total_c[1] + size * price[1]
    mid = (lo + hi) / 2
    print('| %s | %s M, at %s cycles a byte | %.2f–%.2f | %.2f, **%.1f%%** | **%.1f%%** | %.1f%% |' % (name, span(size * price[0], size * price[1], '%.2f'), span(*price, '%.2f'), lo, hi, mid, 100 * mid / base, 100 * (mid - saved[k]) / base, 100 * (mid - saved[k] - trade[k]) / base))
print('\nlimits of 8%%: %.2f and %.2f M cycles' % (0.08 * EXISTING, 0.08 * NEW))
least = 1.1  # M cycles if every step ran at full width without a mispredict, estimated
print('floor: %.1f%% and %.1f%%' % (100 * (least + size * WRITE_EXISTING) / EXISTING, 100 * (least + size * WRITE_NEW[0]) / NEW))
memory = {'sections': size, 'positions of two tiles of 49,152 tokens': 2 * 49152 * 4 / 1e6, 'newline tables for 256 KB of source': 256 / 4 * 1024 / 1e6, 'an index entry every 4 KB of source': 9507037 / 4096 * 8 / 1e6,
          'rows, events, types and the rest (estimated)': 0.25}
print('memory: %.2f MB: %s' % (sum(memory.values()), ', '.join('%s %.2f' % m for m in memory.items())))
