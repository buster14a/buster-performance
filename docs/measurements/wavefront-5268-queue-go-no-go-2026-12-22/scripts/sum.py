import sys,csv,statistics as st
R={}
for f in sys.argv[1:]:
    for r in csv.DictReader(open(f),delimiter='\t'): R.setdefault(r['arm'],[]).append({k:(v if k=='arm' else float(v)) for k,v in r.items()})
base=None
print(f"{'arm':10} n   wall  (q1..q3)        min   ratio  u M    k M    faults ins_u M  GHz   W    mean-core  csw")
for a,v in R.items():
    m=lambda k:st.median(x[k] for x in v)
    w=sorted(x['wall_ms'] for x in v); base=base or st.median(w)
    q=st.quantiles(w,n=4); c=(m('cyc_u')+m('cyc_k'))/1e6
    print(f"{a:10}{len(v):3} {st.median(w):6.3f} ({q[0]:6.3f}..{q[2]:6.3f}) {w[0]:6.3f} {base/st.median(w):5.2f} {m('cyc_u')/1e6:6.1f} {m('cyc_k')/1e6:6.1f} {m('faults'):7.0f} {m('ins_u')/1e6:6.1f} {c/max(m("cpu_ms"),1e-9):5.2f} {st.median(x['joules']/x['wall_ms']*1e3 for x in v):5.1f} {m('cpu_ms')/8:6.2f} {m('csw') if 'csw' in v[0] else 0:6.0f}")
