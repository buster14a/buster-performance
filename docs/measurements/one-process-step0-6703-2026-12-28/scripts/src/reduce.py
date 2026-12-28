#!/usr/bin/env python3
"""reduce.py FILE...: medians for each arm over all rounds of all files (holds), with the spread and the checks on CPUs."""
import sys, statistics as S, collections
rows = collections.OrderedDict(); order = []
for f in sys.argv[1:]:
    head = None
    for l in open(f):
        v = l.rstrip('\n').split('\t')
        if head is None: head = v; continue
        r = dict(zip(head, v)); r['file'] = f; rows.setdefault(r['arm'], []).append(r)
def med(a, k): return S.median(float(r[k]) for r in rows[a])
def q(a, k, p): v = sorted(float(r[k]) for r in rows[a]); return v[min(len(v) - 1, int(p * len(v)))]
print(f'{"arm":<22}{"n":>4}{"wall":>9}{"p25":>8}{"p75":>8}{"best":>8} |{"main":>6}{"plan":>6}{"thr":>6}{"lastobj":>8}{"done":>8}{"exit":>6}{"fresh":>6}{"ms":>6}{"steal":>6} |{"Mcyc u":>8}{"Mcyc k":>8}{"Mins u":>8}{"faults":>8}{"csw":>6}{"MB":>6} | CPUs that worked')
for a in rows:
    n = len(rows[a]); w = med(a, 'wall_ms'); used = []
    for c in range(16):
        k = f'cpu{c}'
        if float(rows[a][0].get(k, 0) or 0) or any(float(r[k]) for r in rows[a]): used.append((c, med(a, k) / 1e6, min(float(r[k]) for r in rows[a]) / 1e6, max(float(r[k]) for r in rows[a]) / 1e6))
    work = [f'{c}:{m:.0f}' for c, m, lo, hi in used if c < 8]; idle = max([hi for c, m, lo, hi in used if c >= 8] or [0]); low = min([lo for c, m, lo, hi in used if c < 8] or [0])
    ex = w - med(a, 'done_ms') if med(a, 'done_ms') else 0
    print(f'{a:<22}{n:>4}{w:>9.3f}{q(a,"wall_ms",.25):>8.3f}{q(a,"wall_ms",.75):>8.3f}{q(a,"wall_ms",0):>8.3f} |{med(a,"main_ms"):>6.2f}{med(a,"plan_ms"):>6.2f}{med(a,"threads_ms"):>6.2f}{med(a,"last_obj_ms"):>8.3f}{med(a,"done_ms"):>8.3f}{ex:>6.2f}{med(a,"fresh"):>6.0f}{med(a,"fresh_ms")/8:>6.2f}{med(a,"steals"):>6.0f} |'
          f'{med(a,"cyc_u")/1e6:>8.1f}{med(a,"cyc_k")/1e6:>8.1f}{med(a,"ins_u")/1e6:>8.1f}{med(a,"faults"):>8.0f}{med(a,"csw"):>6.0f}{med(a,"rss_kb")/1024:>6.0f} | ' + (' '.join(work) + f' M cycles; least of 0-7 in a run {low:.1f}, most of 8-15 {idle:.1f}' if used else 'no counters'))
bad = [(r['arm'], r['round'], r['running']) for a in rows for r in rows[a] if float(r['running']) < 0.999]
print('counters that did not run all the time:', bad[:5] if bad else 'none')
