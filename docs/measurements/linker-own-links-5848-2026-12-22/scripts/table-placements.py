# anp.py DIR: #5906's Release buster-ld (g1) over main's (g0), over fresh copies. A round's value is the difference of the
# builds' mean log times in it, so what slows a whole round cancels; the interval resamples files and rounds.
import sys,glob,math,random,statistics as st
random.seed(1); D=sys.argv[1]; pc=lambda v:(math.exp(v)-1)*100
def tm(v): v=sorted(v); k=len(v)//10; return st.mean(v[k:len(v)-k])
print("| Input | Lanes | main, ms | Rounds | Files a build | Change | 95% interval |\n| --- | --- | ---: | ---: | ---: | ---: | --- |")
for i in 'hello_pie hello_static sqlite_o sqlite_g raddbg synth_o buster_self synth_g synthcpp_o synthcpp_g'.split():
    for m in ('1t','mt'):
        U={'g0':[],'g1':[]}; n=0; ms=[]
        for f in sorted(glob.glob(f'{D}/{i}.{m}.*.tsv')):
            R={}
            for l in open(f):
                c=l.split('\t')
                if len(c)>8 and c[1].isdigit(): assert c[8]=='0'; R.setdefault(int(c[1]),{})[c[0]]=float(c[2])
            k=max(len(r) for r in R.values()); rs=[r for r in R.values() if len(r)==k]; n+=len(rs)
            ref=[st.mean(map(math.log,r.values())) for r in rs]; ms.append(st.median(st.mean(v for q,v in r.items() if q.startswith('g0')) for r in rs)/1000)
            for q in rs[0]: U[q.split('.')[0]].append([math.log(r[q])-e for r,e in zip(rs,ref)])
        p=st.mean(map(tm,U['g1']))-st.mean(map(tm,U['g0']))
        one=lambda u:st.mean(tm(random.choices(v,k=min(len(v),150))) for v in random.choices(u,k=len(u)))
        b=sorted(one(U['g1'])-one(U['g0']) for _ in range(240))
        print(f"| {i.replace('_',' ')} | {'1' if m=='1t' else 'default'} | {st.mean(ms):.3f} | {n} | {len(U['g0'])} | {pc(p):+.2f}% | {pc(b[5]):+.2f} to {pc(b[234]):+.2f}% |")
