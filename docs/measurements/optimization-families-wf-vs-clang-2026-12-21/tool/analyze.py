#!/usr/bin/env python3
"""analyze.py STUDY_DIR RESULTS_DIR: the study's tables from the aggregated runs (aggregate.py) and build.json files.

A configuration's value on a workload is the share of the gap from Wavefront to clang -O2 that it closes, in user
cycles: (wf - config) / (wf - clang-O2). Writes Markdown tables to RESULTS_DIR/tables/.
"""
import collections
import itertools
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cfg as C  # noqa: E402

LUA = ['lua_arithmetic', 'lua_calls', 'lua_closures', 'lua_strings', 'lua_tables']
PROGS = ['sqlite', 'lua', 'rad']
MID = 'SCGILV'
BE = 'KRM'


def read_tsv(path):
    rows = []
    with open(path) as f:
        head = f.readline().rstrip('\n').split('\t')
        for line in f:
            rows.append(dict(zip(head, line.rstrip('\n').split('\t'))))
    return rows


class Data:
    def __init__(self, root, res):
        self.root, self.res = root, res
        self.prog = collections.defaultdict(dict)   # cfg -> workload -> {metric: value}
        raw = collections.defaultdict(dict)
        for r in read_tsv(res + '/prog.tsv'):
            raw[r['config']][r['run']] = {k: float(v) for k, v in r.items() if k not in ('config', 'run')}
        for cfg, runs in raw.items():
            if 'st' in runs:
                self.prog[cfg]['sqlite'] = runs['st']
            if 'rad' in runs:
                self.prog[cfg]['rad'] = runs['rad']
            if all(s in runs for s in LUA):
                self.prog[cfg]['lua'] = {k: sum(runs[s][k] for s in LUA) for k in runs[LUA[0]]}
                for s in LUA:
                    self.prog[cfg][s] = runs[s]
        self.mech = collections.defaultdict(dict)
        if os.path.exists(res + '/mech.tsv'):
            raw = collections.defaultdict(dict)
            for r in read_tsv(res + '/mech.tsv'):
                raw[r['config']][r['run']] = {k: float(v) for k, v in r.items() if k not in ('config', 'run') and v != ''}
            for cfg, runs in raw.items():
                if 'st' in runs:
                    self.mech[cfg]['sqlite'] = runs['st']
                if 'rad' in runs:
                    self.mech[cfg]['rad'] = runs['rad']
                if all(s in runs for s in LUA):
                    keys = set.intersection(*[set(runs[s]) for s in LUA])
                    self.mech[cfg]['lua'] = {k: sum(runs[s][k] for s in LUA) for k in keys}
        self.t2 = collections.defaultdict(dict)
        if os.path.exists(res + '/t2.tsv'):
            for r in read_tsv(res + '/t2.tsv'):
                self.t2[r['config']][r['case']] = float(r['seconds'])
        self.al = collections.defaultdict(dict)
        self.al_class = {}
        if os.path.exists(res + '/al.tsv'):
            for r in read_tsv(res + '/al.tsv'):
                self.al[r['config']][r['kernel']] = float(r['ns_per_element'])
                self.al_class[r['kernel']] = r['class']
        self.build = {}
        for n in os.listdir(root + '/bin'):
            p = '%s/bin/%s/build.json' % (root, n)
            if os.path.exists(p):
                self.build[n] = json.load(open(p))

    def t(self, cfg, w, metric='cycles_u'):
        """Time of a configuration on a workload; workloads: sqlite, lua, rad, lua_*, t2:<case>, al:<class>."""
        if w.startswith('t2:'):
            return self.t2[cfg][w[3:]]
        if w.startswith('al:'):
            cls = w[3:]
            v = [x for k, x in self.al[cfg].items() if self.al_class[k] == cls]
            return math.exp(sum(math.log(x) for x in v) / len(v))
        if w.startswith('alk:'):
            return self.al[cfg][w[4:]]
        return self.prog[cfg][w][metric]

    def has(self, cfg, w):
        try:
            self.t(cfg, w)
            return True
        except KeyError:
            return False

    def share(self, cfg, w, base='wf', top='clang-O2'):
        b, o = self.t(base, w), self.t(top, w)
        return (b - self.t(cfg, w)) / (b - o)

    def ratio(self, cfg, w, top='clang-O2'):
        return self.t(cfg, w) / self.t(top, w)


def mid_name(s):
    s = ''.join(c for c in MID if c in s)
    return 'P' + s if s else 'P.KRM'


def found_name(p, be):
    be = ''.join(c for c in BE if c in be)
    return '%s.%s' % ('P' if p else '0', be or '0')


def shapley(players, value):
    n = len(players)
    out = {}
    for p in players:
        rest = [q for q in players if q != p]
        tot = 0.0
        for k in range(n):
            wgt = math.factorial(k) * math.factorial(n - k - 1) / math.factorial(n)
            for sub in itertools.combinations(rest, k):
                tot += wgt * (value(set(sub) | {p}) - value(set(sub)))
        out[p] = tot
    return out


def effects(players, value):
    """Factorial effects of ln(time): main effects and two-factor interactions, averaged over the other factors."""
    n = len(players)
    main, pair = {}, {}
    for p in players:
        rest = [q for q in players if q != p]
        d = [value(set(s) | {p}) - value(set(s)) for k in range(n) for s in itertools.combinations(rest, k)]
        main[p] = sum(d) / len(d)
    for a, b in itertools.combinations(players, 2):
        rest = [q for q in players if q not in (a, b)]
        d = []
        for k in range(n - 1):
            for s in itertools.combinations(rest, k):
                s = set(s)
                d.append(value(s | {a, b}) - value(s | {a}) - value(s | {b}) + value(s))
        pair[(a, b)] = sum(d) / len(d)
    return main, pair


def fmt(x, d=3):
    return ('%.' + str(d) + 'f') % x


def table(head, rows):
    out = ['| ' + ' | '.join(head) + ' |', '| ' + ' | '.join(['---'] + ['---:'] * (len(head) - 1)) + ' |']
    for r in rows:
        out.append('| ' + ' | '.join(str(x) for x in r) + ' |')
    return '\n'.join(out) + '\n'


def main():
    root, res = sys.argv[1], sys.argv[2]
    d = Data(root, res)
    tdir = res + '/tables'
    os.makedirs(tdir, exist_ok=True)
    cfgs = [c for c in (['wf', 'clang-O0', 'clang-O0-intr', 'clang-O0-x64', 'clang-O1', 'clang-Os', 'clang-O2', 'clang-O3',
                         'clang-O2-x64', 'clang-O2-intr'] + C.lattice()) if all(d.has(c, w) for w in PROGS)]

    # 1. Every configuration: cycles, ratio to clang -O2, share of the gap.
    rows = []
    for c in cfgs:
        r = [c]
        for w in PROGS:
            p = d.prog[c][w]
            r += [fmt(p['cycles_u'] / 1e6, 1), fmt(d.ratio(c, w)), fmt(d.share(c, w))]
        rows.append(r)
    open(tdir + '/all-configs.md', 'w').write(table(
        ['config', 'sqlite Mcyc', '/O2', 'share', 'lua Mcyc', '/O2', 'share', 'rad Mcyc', '/O2', 'share'], rows))

    # 1b. Counters per configuration.
    rows = []
    for c in cfgs:
        for w in PROGS:
            p = d.prog[c][w]
            m = d.mech.get(c, {}).get(w, {})
            def g(k, scale=1e6):
                return fmt(m[k] / scale, 2) if k in m else ''
            rows.append([c, w, fmt(p['task_clock_ms'], 1), fmt(p['cycles_u'] / 1e6, 1), fmt(p['cycles_k'] / 1e6, 2),
                         fmt(p['instructions_u'] / 1e6, 1), fmt(p['instructions_u'] / p['cycles_u'], 2),
                         fmt(p['branches_u'] / 1e6, 1), fmt(p['branch_misses_u'] / 1e6, 3),
                         g('ls_dispatch.ld_dispatch'), g('ls_dispatch.store_dispatch'), g('ls_stlf'),
                         g('l1-dcache-load-misses'), g('ic_tag_hit_miss.instruction_cache_miss'), g('ex_ret_ops'),
                         g('de_src_op_disp.x86_decoder'), g('de_src_op_disp.op_cache'), g('ex_ret_near_ret'),
                         g('l2_cache_req_stat.ic_dc_miss_in_l2'),
                         fmt((p['cycles_u_max'] - p['cycles_u_min']) / p['cycles_u'] * 100, 2)])
    open(tdir + '/counters.md', 'w').write(table(
        ['config', 'workload', 'ms', 'Mcyc:u', 'Mcyc:k', 'Minsn', 'IPC', 'Mbr', 'Mbmiss', 'Mloads', 'Mstores', 'Mstlf',
         'ML1Dmiss', 'ML1Imiss', 'Mops', 'Mops decoder', 'Mops opcache', 'Mret', 'ML2miss', 'range %'], rows))

    out = []

    def section(title):
        out.append('\n## ' + title + '\n')

    # 2. Foundation factorial.
    section('Foundation: P x K x R x M, no other mid-end family (share of the gap, user cycles)')
    rows = []
    for p in (0, 1):
        for k in range(4):
            for be in itertools.combinations(BE, k):
                n = found_name(p, be)
                if n in cfgs:
                    rows.append([n] + [fmt(d.share(n, w)) for w in PROGS] + [fmt(d.ratio(n, w)) for w in PROGS])
    out.append(table(['config', 'sqlite share', 'lua share', 'rad share', 'sqlite /O2', 'lua /O2', 'rad /O2'], rows))
    players = ['P', 'K', 'R', 'M']
    for w in PROGS:
        def v(s, w=w):
            return d.share(found_name('P' in s, [c for c in BE if c in s]), w)
        def lv(s, w=w):
            return math.log(d.t(found_name('P' in s, [c for c in BE if c in s]), w))
        sh = shapley(players, v)
        main_e, pair_e = effects(players, lv)
        out.append('%s: Shapley shares (of the wf to clang -O2 gap; they sum to %s - %s): %s\n' % (
            w, fmt(v(set(players))), fmt(v(set())), ', '.join('%s %s' % (p, fmt(sh[p])) for p in players)))
        out.append('%s: main effects on ln(cycles): %s; interactions: %s\n' % (
            w, ', '.join('%s %s' % (p, fmt(main_e[p])) for p in players),
            ', '.join('%s%s %s' % (a, b, fmt(x)) for (a, b), x in sorted(pair_e.items(), key=lambda kv: -abs(kv[1])))))

    # 3. Mid-end factorial.
    section('Mid-end: every subset of S C G I L V on P.KRM')
    players = list(MID)
    for w in PROGS:
        def v(s, w=w):
            return d.share(mid_name(s), w)
        def lv(s, w=w):
            return math.log(d.t(mid_name(s), w))
        sh = shapley(players, v)
        main_e, pair_e = effects(players, lv)
        first = {p: v({p}) - v(set()) for p in players}
        last = {p: v(set(players)) - v(set(players) - {p}) for p in players}
        out.append('### %s: P.KRM closes %s, PSCGILV %s\n' % (w, fmt(v(set())), fmt(v(set(players)))))
        out.append(table(['family', 'added first', 'removed last', 'Shapley', 'main effect ln'],
                         [[p, fmt(first[p]), fmt(last[p]), fmt(sh[p]), fmt(main_e[p])] for p in players]))
        out.append('interactions (ln cycles, negative = the pair saves more together): %s\n' % ', '.join(
            '%s%s %s' % (a, b, fmt(x)) for (a, b), x in sorted(pair_e.items(), key=lambda kv: -abs(kv[1]))))

    # 4. Portfolios.
    section('Smallest portfolios')

    def fams(c):
        if c.startswith('clang-') or c == 'wf':
            return None
        k = C.Config(c)
        if k.extras and k.extras != ['layout']:
            return None
        return (k.mid, k.be + ('l' if k.extras else ''))

    lat = [(c, fams(c)) for c in cfgs if fams(c) is not None]
    for th in (0.8, 0.9, 0.95):
        for scope in PROGS + ['all three']:
            ws = PROGS if scope == 'all three' else [scope]
            ok = [(len(f[0]) + len(f[1]), c, min(d.share(c, w) for w in ws)) for c, f in lat
                  if all(d.share(c, w) >= th for w in ws)]
            ok.sort()
            if ok:
                n = ok[0][0]
                best = [x for x in ok if x[0] == n]
                out.append('- %d%% on %s: %d families: %s\n' % (th * 100, scope, n, '; '.join(
                    '`%s` (%s)' % (c, fmt(s)) for _, c, s in sorted(best, key=lambda x: -x[2])[:6])))
            else:
                out.append('- %d%% on %s: no measured configuration\n' % (th * 100, scope))

    # 5. Greedy path over the mid-end.
    section('Greedy path over the mid-end on P.KRM (worst of the three programs)')
    cur = set()
    rows = [['P.KRM'] + [fmt(d.share('P.KRM', w)) for w in PROGS]]
    while len(cur) < len(MID):
        best = max((p for p in MID if p not in cur), key=lambda p: min(d.share(mid_name(cur | {p}), w) for w in PROGS))
        cur |= {best}
        rows.append([mid_name(cur)] + [fmt(d.share(mid_name(cur), w)) for w in PROGS])
    out.append(table(['config', 'sqlite', 'lua', 'rad'], rows))

    # 6. Others: weaker back ends under the full mid-end, extras, references.
    section('The full mid-end on weaker back ends, parts of M, and references')
    rows = []
    for c in cfgs:
        f = fams(c)
        if f is None or (f[0] == 'PSCGILV' and f[1] != 'KRM') or (f[0] == 'P' and 'b' in f[1]):
            rows.append([c] + [fmt(d.share(c, w)) for w in PROGS] + [fmt(d.ratio(c, w)) for w in PROGS])
    out.append(table(['config', 'sqlite share', 'lua share', 'rad share', 'sqlite /O2', 'lua /O2', 'rad /O2'], rows))

    # 6b. Named groups.
    def group(title, names):
        section(title)
        rows = [[c] + [fmt(d.share(c, w)) for w in PROGS] + [fmt(d.ratio(c, w)) for w in PROGS] +
                [fmt(d.prog[c][w]['instructions_u'] / d.prog['clang-O2'][w]['instructions_u'], 2) for w in PROGS]
                for c in names if c in cfgs]
        out.append(table(['config', 'sqlite share', 'lua share', 'rad share', 'sqlite /O2', 'lua /O2', 'rad /O2',
                          'sqlite insn/O2', 'lua insn/O2', 'rad insn/O2'], rows))

    group('The origin: Wavefront, clang -O0 and the lattice without any family',
          ['wf', 'clang-O0', '0.0+fe0+be0', '0.0+be0', '0.0+fe0', '0.0', 'P.KRM+fe0', 'P+fp', 'P.KRM'])
    group('Layout: block placement, branch folding and tail duplication',
          ['PSCGILV', 'PSCGILV+nolayout', 'PSCGILV+noplace', 'PSCGILV+nofold', 'PSCGILV+notaildup',
           'P.KRM', 'P+nolayout', 'P+noplace', 'P+nofold'])
    group('Promotion without aggregate splitting', ['P.KRM', 'P+nosroa', 'PSCGILV', 'PSCGILV+nosroa'])
    group('Portfolio candidates on cheaper back ends',
          ['PI', 'PI.RM', 'PI.bM', 'PSCI', 'PSCI.RM', 'PSCI.KbM', 'PSCI.bM', 'PSCI.KR', 'PSCI.KR+layout', 'PSCI.R',
           'PSCI.R+layout', 'PSCI.b+layout', 'PSCGILV.RM', 'PSCGILV.KbM', 'PSCGILV.KR', 'PSCGILV'])

    # 6c. Bottom-up: what each step removes, per workload.
    section('Bottom-up: counters along the path (millions; cycles per removed instruction is the step\'s cycles saved over instructions saved)')
    path = ['wf', 'clang-O0', '0.0', 'P.R', 'P.RM', 'P.KRM', 'PI', 'PCI', 'PSCI', 'PSCGILV', 'clang-O2']
    for w in PROGS:
        rows = []
        prev = None
        for c in path:
            if c not in cfgs:
                continue
            p = d.prog[c][w]
            m = d.mech.get(c, {}).get(w, {})
            def g(k):
                return fmt(m[k] / 1e6, 1) if k in m else ''
            step = ''
            if prev is not None:
                di = prev['instructions_u'] - p['instructions_u']
                dc = prev['cycles_u'] - p['cycles_u']
                step = fmt(dc / di, 3) if abs(di) > 1e6 else ''
            rows.append([c, fmt(p['cycles_u'] / 1e6, 1), fmt(p['instructions_u'] / 1e6, 1), fmt(p['instructions_u'] / p['cycles_u'], 2),
                         g('ex_ret_ops'), g('ls_dispatch.ld_dispatch'), g('ls_dispatch.store_dispatch'), g('ls_stlf'),
                         fmt(p['branches_u'] / 1e6, 1), fmt(p['branch_misses_u'] / 1e6, 3), g('ex_ret_near_ret'),
                         g('l1-dcache-load-misses'), g('ic_tag_hit_miss.instruction_cache_miss'),
                         g('de_src_op_disp.x86_decoder'), g('l2_cache_req_stat.ic_dc_miss_in_l2'), fmt(p['cycles_k'] / 1e6, 2), step])
            prev = p
        out.append('### ' + w + '\n')
        out.append(table(['config', 'cycles:u', 'insns', 'IPC', 'ops', 'loads', 'stores', 'STLF', 'branches', 'bmiss', 'returns',
                          'L1D miss', 'L1I miss', 'decoder ops', 'L2 miss', 'cycles:k', 'cyc/insn removed'], rows))

    # 7. Kernels.
    if d.t2 and d.al:
        section('Track 2 and array loops: time over clang -O2 znver5 (lower is better)')
        cases = sorted(d.t2['clang-O2'])
        classes = sorted(set(d.al_class.values()))
        show = [c for c in ['wf', 'clang-O0', '0.0', '0.KRM', 'P.0', 'P.R', 'P.KR', 'P.KRM', 'PS', 'PC', 'PG', 'PI', 'PL', 'PV', 'PLV', 'PSL',
                            'PSLV', 'PSCL', 'PSCLV', 'PSCGL', 'PSCGLV', 'PSCGIL', 'PSCGILV', 'PSCGILV.KR', 'PSCGILV.RM', 'PSCGILV.KM',
                            'PSCGILV.0', 'PSCGILV+x64', 'PSCGIL+x64', 'clang-O2-x64', 'clang-O3', 'clang-O2']
                if c in d.t2 and c in d.al]
        rows = [[c] + [fmt(d.t(c, 'al:' + k) / d.t('clang-O2', 'al:' + k), 2) for k in classes] +
                [fmt(d.t2[c][k] / d.t2['clang-O2'][k], 2) for k in cases] for c in show]
        out.append(table(['config'] + ['al ' + k for k in classes] + [k for k in cases], rows))
        section('Kernels: Shapley shares over S C G I L V on P.KRM, share of the wf to clang -O2 gap in ln(time)')
        rows = []
        for w in ['al:' + k for k in classes] + ['t2:' + k for k in cases]:
            if not all(d.has(mid_name(s), w) for k in range(7) for s in itertools.combinations(MID, k)):
                continue
            b, o = math.log(d.t('wf', w)), math.log(d.t('clang-O2', w))
            if abs(b - o) < 0.05:
                rows.append([w, fmt(d.t('wf', w) / d.t('clang-O2', w), 2)] + ['gap < 5%'] + [''] * 7)
                continue
            def v(s, w=w, b=b, o=o):
                return (b - math.log(d.t(mid_name(s), w))) / (b - o)
            sh = shapley(list(MID), v)
            rows.append([w, fmt(d.t('wf', w) / d.t('clang-O2', w), 2), fmt(v(set()), 2)] + [fmt(sh[p], 2) for p in MID] + [fmt(v(set(MID)), 2)])
        out.append(table(['workload', 'wf / O2', 'P.KRM'] + list(MID) + ['PSCGILV'], rows))

    open(tdir + '/analysis.md', 'w').write('\n'.join(out))
    print('\n'.join(out))


main()
