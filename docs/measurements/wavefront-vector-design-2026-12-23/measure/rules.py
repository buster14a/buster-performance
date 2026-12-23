# rules.py DIR: the two answers from DIR's bench-PAD.txt and wf.txt. rules.py --self-test: made-up numbers for which each answer is known.
import math,sys,random
from collections import defaultdict
PADS=(0,16,32,48); LIMIT=1.02
T={2:4.303,3:3.182,24:2.064,99:1.984}
def interval(logs): # logs[pad] = one log ratio a round. The wider of two: over all rounds, and over the placements' means
    def t(v): m=sum(v)/len(v); s=math.sqrt(sum((x-m)**2 for x in v)/(len(v)-1)); return m,T[len(v)-1]*s/math.sqrt(len(v))
    every=[x for p in PADS for x in logs[p]]; m,a=t(every); _,b=t([sum(logs[p])/len(logs[p]) for p in PADS]); h=max(a,b)
    return math.exp(m),math.exp(m-h),math.exp(m+h)
def says(i): return 'at least' if i[1]>=LIMIT else 'below' if i[2]<LIMIT else 'inconclusive'
def ratio(cycles,kernels,slow,fast): # the geometric mean over the kernels, for each round
    return {p:[sum(math.log(cycles[p,k,slow][r]/cycles[p,k,fast][r]) for k in kernels)/len(kernels) for r in range(len(cycles[p,kernels[0],slow]))] for p in PADS}
def answers(cycles,wf,show=print):
    out={}
    def row(name,kernels,slow,fast): i=interval(ratio(cycles,kernels,slow,fast)); show('%-44s %.3f  [%.3f, %.3f]  %s'%((name,)+i+(says(i),))); return says(i)
    show('Planted: 4%% more calls must read "at least"'); out['planted']=row('  late / even',['axpy512','dot512','poly512','mix512'],'late','even')
    show('Do wide slots need alignment?')
    tile=row('  tile, 16 bytes off / aligned',['tile'],'16','0'); row('  tile, 32 / aligned (no rule)',['tile'],'32','0'); row('  tile, 48 / aligned (no rule)',['tile'],'48','0')
    i=interval({p:[math.log(a/b) for a,b in zip(wf[p,16],wf[p,0])] for p in PADS}); comp=says(i); show('%-44s %.3f  [%.3f, %.3f]  %s'%(('  buster-wf-cc on sqlite3.c, 16 off / aligned',)+i+(comp,)))
    out['align']='unaligned' if (tile,comp)==('below','below') else 'align'
    for w in ('512','256'):
        ks=[k+w for k in('axpy','dot','poly','mix')]; show('Scalar SSE forms beside wide values in zmm0-15, %s bits'%w)
        s=row('  SSE / VEX',ks,'sse','vex'); out['vex'+w]='stage 1b' if s=='at least' else 'stage 4'
        for k in ks: row('    %s (no rule)'%k,[k],'sse','vex')
        row('  SSE after vzeroupper / VEX (no rule)',ks,'vz','vex'); row('  SSE, wide work in zmm16-31 / VEX (no rule)',ks,'up','vex')
    return out
def read(d):
    cycles=defaultdict(list); wf=defaultdict(list)
    for p in PADS:
        for l in open('%s/bench-%d.txt'%(d,p)): r,k,a,c=l.split('\t'); cycles[p,k,a].append(float(c))
    for l in open(d+'/wf.txt'): p,s,c=l.split()[:3]; wf[int(p),int(s)].append(float(c))
    return cycles,wf
def self_test():
    ok=True
    def case(name,want,sse=1.0,tile=1.0,comp=1.0,late=1.04,place=0.0,noise=0.003):
        nonlocal ok; g=random.Random(7); cycles=defaultdict(list); wf=defaultdict(list)
        for n,p in enumerate(PADS):
            for _ in range(25):
                j=lambda:g.gauss(1,noise)
                for w in('512','256'):
                    for k in('axpy','dot','poly','mix'):
                        for a in('sse','vex','vz','up'): cycles[p,k+w,a].append(1000*j()*(sse*(1+place*(n-1.5)) if a=='sse' else 1))
                        cycles[p,k+w,'even'].append(1000*j()); cycles[p,k+w,'late'].append(1000*late*j())
                for s in('0','16','32','48'): cycles[p,'tile',s].append(1000*j()*(tile if s=='16' else 1))
                for s in(0,16): wf[p,s].append(1e7*j()*(comp if s else 1))
        got=answers(cycles,wf,show=lambda *a:None); good=all(got[k]==v for k,v in want.items()); ok&=good; print('ok  ' if good else 'BAD ',name,got)
    case('nothing differs',{'planted':'at least','align':'unaligned','vex512':'stage 4','vex256':'stage 4'})
    case('SSE slower by 5%',{'vex512':'stage 1b','vex256':'stage 1b'},sse=1.05)
    case('SSE slower by 2%, on the limit',{'vex512':'stage 4'},sse=1.02)
    case('SSE slower by 5%, but only at some placements',{'vex512':'stage 4'},sse=1.05,place=0.05)
    case('the tile slower by 10%',{'align':'align'},tile=1.10)
    case('only the compile slower by 4%',{'align':'align'},comp=1.04)
    case('the tile on the limit',{'align':'align'},tile=1.02)
    case('the planted arm is not slower',{'planted':'below'},late=1.0)
    return ok
if sys.argv[1]=='--self-test': sys.exit(not self_test())
r=answers(*read(sys.argv[1])); print('\nAnswers:',r)
if r['planted']!='at least': sys.exit('The planted arm was not seen: no answer counts.')
