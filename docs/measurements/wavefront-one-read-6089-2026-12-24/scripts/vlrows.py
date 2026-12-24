#!/usr/bin/env python3
# vlrows.py CC OPT [MAIN]: every row of the values suite's refusal tables through both drivers: which verdicts or messages differ
import sys,os,subprocess,concurrent.futures as F
S='/tmp/claude-0/s/895168080754/scratchpad/'; D=S+'vl/'; os.makedirs(D,exist_ok=True); L=['-O2']
R=[l.rstrip('\n').split('\t') for l in open(S+'t/vlrows.tsv')]
def msg(e):
    m=[l for l in e.split('\n') if 'error' in l][:1]; return (m[0].split('): ',1)[-1].split('error: ')[-1] if m else '')[:150]
def one(x):
    k,r=x; b=f'{D}{k}'; open(b+'.c','wb').write(bytes.fromhex(r[5])); std=[r[4]] if r[4].startswith('-') else ['-std='+r[4]] if r[4] else []; out=[]
    for n,c in cs:
        o=f'{b}.{n}.o'
        if os.path.exists(o): os.remove(o)
        try: q=subprocess.run(c+std+['-w','-c',b+'.c','-o',o],capture_output=True,timeout=60); out.append((q.returncode,msg(q.stderr.decode('latin1')),os.path.exists(o)))
        except subprocess.TimeoutExpired: out.append((99,'timeout',False))
    return k,r,out
cs=[('cc',[sys.argv[1]]),('opt',[sys.argv[2]]+L)]+([('main',[sys.argv[3]]+L)] if len(sys.argv)>3 else [])
with F.ThreadPoolExecutor(4) as ex: Q=list(ex.map(one,enumerate(R)))
bad=0
for k,r,o in Q:
    if o[0][:2]!=o[1][:2] or (o[1][0]!=0)==o[1][2]:
        bad+=1; same=len(o)>2 and o[2][:2]==o[1][:2]
        print(f'{r[0]} {r[1]} | cc {o[0][0]} {o[0][1]} | opt {o[1][0]} {o[1][1]} | {"main same as opt" if same else "main "+str(o[2][:2]) if len(o)>2 else ""} | {bytes.fromhex(r[5]).decode("latin1")[-150:]!r}')
print(len(Q),'rows,',sum(1 for _,_,o in Q if o[0][0]==1),'refused by cc,',bad,'differ')
