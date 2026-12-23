# holds.py: of the published comparison (linker-matrix-5842b), the lead at equal work and with default options in each hold alone,
# and main's equal work against main's default, by default lanes and one lane
import glob,math,os,statistics as st
R='/home/user/buster-performance/docs/measurements/linker-matrix-5842b-2026-12-22/results/time/'
P=['bald','baldn','wild','mold','lld']
v=lambda r,n,m: math.sqrt(r[n+'_'+m]*r[n+'_b_'+m]) if n in('main','main_eq','morn') else r[n+'_'+m]
worst={}
for k in ['hello_pie','hello_static','sqlite_o','sqlite_g','raddbg','synth_o','synth_g','buster_self','synthcpp_o','synthcpp_g']:
    for m,modes,holds in (('mt','mt',(1,2)),('1t','1t',(1,2)),('1u','1u',(3,4))):
        out=[]
        for s in ('warm','fresh') if m!='1u' else ('warm',):
            for h in holds:
                d={}
                for l in list(open(R+'%s.%s.h%d.tsv'%(k,s,h)))[1:]:
                    f=l.split('\t'); d.setdefault(int(f[1]),{})[f[0]]=float(f[2])
                n=max(map(len,d.values())); d=[r for r in d.values() if len(r)==n]
                best=min(P,key=lambda p:st.median(v(r,p,m) for r in d))
                out.append((s[0]+str(h),best,st.median(v(r,best,m)/v(r,'main_eq',m) for r in d),st.median(v(r,'main_eq',m)/v(r,'main',m) for r in d)))
        a=[o[2] for o in out if o[0][0]=='w']; c=[o[3] for o in out if o[0][0]=='w']
        print('%-13s %s'%(k,m),' '.join('%s %s %.2f (%.3f)'%o for o in out),'| holds apart: lead %.1f%%, cost %.1f%%'%(100*abs(a[0]/a[1]-1),100*abs(c[0]/c[1]-1)))
