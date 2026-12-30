#!/usr/bin/env python3
# gap.py RESULTS... : for each row the time now, what 1.5 and 1.25 times A's speed would be, and what is missing, with the profile's parts of the present build (out/FH, profkind.py's groups) in ms
import subprocess,sys,re,os,collections,statistics as s
W=os.environ['WF_SCRATCH']; t=subprocess.run([sys.executable,W+'/tools/profkind.py',f'{W}/out/FH={sys.argv[1]}:H'],capture_output=True,text=True).stdout
ms=collections.defaultdict(lambda:collections.defaultdict(list))
for f in sys.argv[1:]:
    for l in open(f):
        p=l.split()
        if len(p)==11: ms[p[0].replace(':','_')][p[2]].append(float(p[4])/1e6)
h=None
for l in t.split('\n'):
    c=[x.strip() for x in l.strip().strip('|').split('|')]
    if len(c)<5 or c[0].startswith('---'): continue
    if h is None: h=c; continue
    r=c[0]; a=s.median(ms[r]['A']); n=s.median(ms[r]['H']); parts=sorted(((float(x),k) for k,x in zip(h[1:-1],c[1:-1])),reverse=True); goal=a/1.5; miss=n-goal; k=0; acc=0
    for v,_ in parts:
        if acc>=miss: break
        acc+=v; k+=1
    print('%-11s A %.2f now %.2f | 1.5 is %.2f, missing %.2f ms (%.0f%% of now) | 1.25 is %.2f, missing %.2f (%.0f%%) | parts: %s | whole parts that would have to be free: %d'%(r,a,n,goal,miss,100*miss/n,a/1.25,n-a/1.25,100*(n-a/1.25)/n,', '.join('%s %.0f%%'%(k2,100*v/n) for v,k2 in parts[:5]),k if miss>0 else 0))
