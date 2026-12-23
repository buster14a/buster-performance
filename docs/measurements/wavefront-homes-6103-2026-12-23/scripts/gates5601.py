# anag.py DIR ARM...: #5601's gates by placement, means of the rounds' means of five
import json,sys,statistics as st,glob
d=sys.argv[1]; arms=sys.argv[2:]
def val(a,mode,pad,ev,pas):
    v=[]
    for f in glob.glob(f'{d}/{a}_{mode}_p{pad}_pass{pas}_r*.json'):
        for l in open(f):
            try: j=json.loads(l)
            except ValueError: continue
            if j.get('event','').startswith(ev): v.append(float(j['counter-value']))
    return st.mean(v)
print('| Arm, pad | full | without finalize | front end | Finalize | Opt-1 and B1 | Kernel, added | Instructions | Mispredicts |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for a in arms:
    rows=[]
    for p in (0,528,1056,1584):
        c={m:val(a,m,p,'cycles',1)/1e6 for m in('full','skip_fin','fe_only')}; k={m:val(a,m,p,'cycles',2)/1e6 for m in('full','fe_only')}
        r=(c['full'],c['skip_fin'],c['fe_only'],c['full']-c['skip_fin'],c['full']-22.35,k['full']-k['fe_only'],val(a,'full',p,'instructions',1)/1e6,val(a,'full',p,'branch-misses',1)/1e3)
        rows.append(r); print(f'| {a}, {p} | '+' | '.join('%.2f M'%x for x in r[:7])+' | %.0f K |'%r[7])
    m=[st.median(x) for x in zip(*rows)]; print(f'| **{a}, median** | '+' | '.join('%.2f M'%x for x in m[:7])+' | %.0f K |'%m[7])
