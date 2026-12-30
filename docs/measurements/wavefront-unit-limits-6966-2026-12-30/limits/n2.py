import sys; sys.argv=['r.py']
exec(open('r.py').read().split("if __name__")[0].replace("os.makedirs('u',exist_ok=True)","R0=dict(R);R.clear();os.makedirs('u',exist_ok=True)"))
D={}
def forms(d):
    return {'spill':'return '+'a*b+('*d+'a'+')'*d+';','spillm':'return '+'s->v*('*d+'a'+')'*d+';','spilld':'return '+'gd*('*d+'a'+')'*d+';','spillld':'return '+'gl*('*d+'gl'+')'*d+';','sub':'return '+'s->a['*d+'0'+']->v'*d+';',
     'spillbf':'return '+'s->b*a-('*d+'a'+')'*d+';','cmp':'return '+'(gd<a)+('*d+'a'+')'*d+';','call':'return '+'a*b+cc(a,'*d+'b'+')'*d+';','calld':'return '+'gd+cc(a,gb,gl,'*d+'b'+')'*d+';','asg':'return '+'s->v+=a*b+('*d+'a'+')'*d+';','asgb':'return '+'s->b=(a+b)*('*d+'a'+')'*d+';','st':'return ('+'s->n->v?a:('*d+'gb.c[2]'+')'*d+');','neg':'return '+'-~!'*d+'a;','cast':'return '+'(char)(double)'*d+'a;','casti':'return '+'(__int128)(long double)'*d+'a;','idiv':'return '+'a/(b|1)%('*d+'a'+'|1)'*d+';','u2d':'return '+'(unsigned long)(double)('*d+'a'+')'*d+';','inc':'return '+'s->v+++('*d+'s->v++'+')'*d+';','sh':'return '+'(a<<b)-('*d+'a'+')'*d+';','ptr':'return '+'(s->n+a)-(s->n+('*d+'a'+'))'*d+';','vol':'return '+'vv-('*d+'vv'+')'*d+';','and':'return '+'a&&(b||('*d+'a'+'))'*d+';'}
from concurrent.futures import ThreadPoolExecutor

MASKS=[0x33]
DEP={'asgb':31,'ptr':31,'asg':31,'cmp':62,'spillm':62,'vol':62,'spill':62,'sh':62,'inc':62,'spillbf':62,'and':31,'st':62,'neg':20,'calld':200,'idiv':62,'spilld':62,'call':200,'cast':7,'casti':7,'u2d':7}
def one(a):
    k,d,g=a; n=f'N{k}{d}'
    return k,g,run((n,g))
for k,d in DEP.items(): open(f'u/N{k}{d}.c','w').write(P+''.join(fn(i,q,A,forms(d)[k],'') for i,q in enumerate(fills)))
with ThreadPoolExecutor(4) as ex: L=list(ex.map(one,[(k,d,g) for k,d in DEP.items() for g in MASKS]))
print('mask','   ',[hex(m) for m in MASKS])
for k in DEP: print(f'{k:8}',[r[2] for kk,g,r in L if kk==k],{r[4][:60] for kk,g,r in L if kk==k and r[3]} or '')
