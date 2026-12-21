# spelled.py MAP PERIOD RUNS SAMPLES...: the spelled-literal path (wf_pp_spell_lit_value_cold, wf_restore_spelled_ints_range):
# loads by serving level, stores, the files the loads from L3 fall in, their latency. Thousands a compile. SAMPLES are
# res/*.misses.txt (loads not served from L1) or the full sample files (.zst, not stored: res/full-samples.sha256).
import sys, collections, statistics
import attribute as A
tabs, sized, counts, maps, runs, ptr = A.load(sys.argv[1])
at = A.Attr(tabs, sized, counts, maps, ptr)
scale = int(sys.argv[2]) / int(sys.argv[3]) / 1000.0
FN = ('wf_pp_spell_lit_value_cold', 'wf_restore_spelled_ints_range')
for path in sys.argv[4:]:
    lv = {f: collections.Counter() for f in FN}; where = collections.Counter(); lat = []
    for l in (A.zstd_text(path) if path.endswith('.zst') else open(path).read()).split('\n'):
        f = l.split()
        if len(f) < 5 or f[4] not in FN: continue
        ds = int(f[1], 16); lvl = (ds >> 5) & 0x3fff
        if not (ds & 0x1f) & 2: lv[f[4]]['stores'] += 1; continue
        k = 'L1' if lvl & 0x8 else 'L2' if lvl & 0x20 else 'L3' if lvl & 0x40 else 'memory' if lvl & 0x780 else 'other'
        lv[f[4]][k] += 1
        if k == 'L3' and f[4] == FN[0]: where[at.name(int(f[0], 16))] += 1; lat.append(int(f[2]))
    print(path.split('/')[-1])
    for fn in FN: print('    %-32s' % fn + ' '.join('%s %.1f' % (k, lv[fn][k] * scale) for k in ('L1', 'L2', 'L3', 'memory', 'other', 'stores')))
    if lat: print('    from L3: median latency %d cycles, over 1,000 cycles %d of %d samples; %s' % (statistics.median(lat), sum(1 for w in lat if w > 1000), len(lat), ', '.join('%s %.1f' % (n, c * scale) for n, c in where.most_common(4))))
