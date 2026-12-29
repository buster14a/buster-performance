import sys,subprocess,collections,re
# ann.py BIN COUNTS ARMS FN RUNS N: samples by address in FN, for each arm-p0..; prints the top addresses with their instruction
B,F,A,FN,runs,N=sys.argv[1],sys.argv[2],sys.argv[3],sys.argv[4],int(sys.argv[5]),int(sys.argv[6]); K=float(sys.argv[7]) if len(sys.argv)>7 else 200.003
P=[0,1056,2112,3168]; tot=collections.Counter(); off={}
for p in P:
    e=f'{B}/{A}-p{p}'; o=subprocess.run(['nm','-S',e],capture_output=True,text=True).stdout
    m=re.search(r'^(\w+) (\w+) \w '+FN+r'$',o,re.M); off[f'{A}-p{p}']=(int(m[1],16),int(m[2],16))
for l in open(F):
    c,ip,n=l.split()
    if c in off:
        d=int(ip,16)-off[c][0]
        if 0<=d<off[c][1]: tot[d]+=int(n)
k=K/runs/4; print(FN,'total',round(sum(tot.values())*k,1),'size',off[f'{A}-p0'][1])
s,z=off[f'{A}-p0']; dis=subprocess.run(['objdump','-d','--no-show-raw-insn',f'--start-address={s}',f'--stop-address={s+z}',f'{B}/{A}-p0'],capture_output=True,text=True).stdout
I=[(int(m[1],16)-s,m[2]) for m in re.finditer(r'^\s*([0-9a-f]+):\t(.*)$',dis,re.M)]
top=dict(tot.most_common(N))
for i,(o,t) in enumerate(I):
    if o in top: print(f'{o:6x} {tot[o]*k:7.1f}  {I[i-1][1][:60]:60s} || {t[:70]}')
