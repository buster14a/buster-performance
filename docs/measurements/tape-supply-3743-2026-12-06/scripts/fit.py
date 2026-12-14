#!/usr/bin/env python3
# fit.py: per-function least squares over the sampled events: what a misprediction, an op-cache miss, an
# instruction-cache miss and a decoder op are each worth in empty-queue cycles and in starved dispatch slots.
import re, sys, numpy as np
D = 'logs/'
files = {
 'cycles': (D + 'prof-base1/sqlite3.cycles.txt', 70637509),
 'instr': (D + 'prof-base1/sqlite3.instructions.txt', 174051007),
 'misp': (D + 'prof-base1/sqlite3.branch-misses.txt', 803000),
 'empty': (D + 'prof-top2/sqlite3.de_op_queue_empty_u.txt', 20592841),
 'ocm': (D + 'prof-top2/sqlite3.op_cache_hit_miss_op_cache_miss_u.txt', 12741846),
 'icm': (D + 'prof-top2/sqlite3.ic_tag_hit_miss_instruction_cache_miss_u.txt', 9564008),
 'starved': (D + 'prof-top1/sqlite3.de_no_dispatch_per_slot_no_ops_from_frontend_u.txt', 256474652),
 'backend': (D + 'prof-top1/sqlite3.de_no_dispatch_per_slot_backend_stalls_u.txt', 83837127),
 'dec': (D + 'prof-top1/sqlite3.de_src_op_disp_x86_decoder_u.txt', 42613856),
 'disp': (D + 'prof-top1/sqlite3.de_src_op_disp_all_u.txt', 236921234),
 'ret': (D + 'prof-top1/sqlite3.ex_ret_ops_u.txt', 167101792),
}
t = {}
for k, (p, total) in files.items():
    rows = {}
    for line in open(p):
        m = re.match(r'\s*([0-9.]+)%\s+(\d+)\s+\[(.)\]\s+(\S+)', line)
        if m and m.group(3) == '.': rows[m.group(4)] = rows.get(m.group(4), 0) + int(m.group(2))
    s = sum(rows.values())
    for f, v in rows.items(): t.setdefault(f, {})[k] = v / s * total
funcs = [f for f, v in t.items() if v.get('cycles', 0) > 60000 and (f.startswith('tape_') or f.startswith('front_'))]
def col(k): return np.array([t[f].get(k, 0.0) for f in funcs])
print(len(funcs), 'functions,', '%.1f%% of the cycles' % (100 * col('cycles').sum() / 70637509))
def fit(y, xs, label):
    X = np.stack([col(x) for x in xs], axis=1); Y = col(y)
    w = 1 / np.sqrt(np.maximum(col('cycles'), 1))  # samples' noise grows as the root of the count
    coef, res, rank, sv = np.linalg.lstsq(X * w[:, None], Y * w, rcond=None)
    pred = X @ coef
    r2 = 1 - ((Y - pred) ** 2).sum() / ((Y - Y.mean()) ** 2).sum()
    print('%-9s = %s   (R2 %.3f; shares of the total: %s)' % (label, ' + '.join('%.2f x %s' % (c, x) for c, x in zip(coef, xs)), r2, ', '.join('%s %.1f M' % (x, c * col(x).sum() / 1e6) for c, x in zip(coef, xs))))
fit('empty', ['misp'], 'empty')
fit('empty', ['misp', 'ocm'], 'empty')
fit('empty', ['misp', 'icm'], 'empty')
fit('empty', ['misp', 'ocm', 'icm'], 'empty')
fit('empty', ['misp', 'dec'], 'empty')
fit('starved', ['misp'], 'starved')
fit('starved', ['misp', 'dec'], 'starved')
fit('starved', ['misp', 'ocm'], 'starved')
fit('starved', ['misp', 'dec', 'icm'], 'starved')
fit('starved', ['misp', 'dec', 'instr'], 'starved')
fit('cycles', ['instr', 'misp'], 'cycles')
fit('cycles', ['instr', 'misp', 'dec'], 'cycles')
fit('cycles', ['instr', 'misp', 'ocm'], 'cycles')
fit('cycles', ['instr', 'misp', 'icm'], 'cycles')
fit('cycles', ['instr', 'misp', 'dec', 'backend'], 'cycles')
fit('cycles', ['ret', 'misp', 'dec', 'backend'], 'cycles')
gen = [f for f in funcs if f.startswith('tape_cc') or f.startswith('tape_x')]
fr = [f for f in funcs if f.startswith('front_')]
for name, fs in (('generator', gen), ('front', fr)):
    s = lambda k: sum(t[f].get(k, 0) for f in fs)
    print('%-10s cycles %.2f M instr %.2f M misp %.3f M empty %.2f M (%.1f a misprediction) starved slots %.1f M of which whole cycles %.1f M, in part %.1f M; decoder ops %.2f M of %.2f M dispatched; op-cache misses %.2f M, ic misses %.2f M; backend %.1f M slots; retired %.1f M' % (name, s('cycles') / 1e6, s('instr') / 1e6, s('misp') / 1e6, s('empty') / 1e6, s('empty') / s('misp'), s('starved') / 1e6, 8 * s('empty') / 1e6, (s('starved') - 8 * s('empty')) / 1e6, s('dec') / 1e6, s('disp') / 1e6, s('ocm') / 1e6, s('icm') / 1e6, s('backend') / 1e6, s('ret') / 1e6))
