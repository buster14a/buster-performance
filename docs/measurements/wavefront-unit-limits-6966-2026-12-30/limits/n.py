import sys; sys.argv=['r.py']
exec(open('r.py').read().split("if __name__")[0].replace("os.makedirs('u',exist_ok=True)","R0=dict(R);R.clear();os.makedirs('u',exist_ok=True)"))
D={}
def forms(d):
    return {'spill':'return '+'a*b+('*d+'a'+')'*d+';','spillm':'return '+'s->v*('*d+'a'+')'*d+';','spilld':'return '+'gd*('*d+'a'+')'*d+';','spillld':'return '+'gl*('*d+'gl'+')'*d+';','sub':'return '+'s->a['*d+'0'+']->v'*d+';',
     'spillbf':'return '+'s->b*a-('*d+'a'+')'*d+';','cmp':'return '+'(gd<a)+('*d+'a'+')'*d+';','call':'return '+'a*b+cc(a,'*d+'b'+')'*d+';','calld':'return '+'gd+cc(a,gb,gl,'*d+'b'+')'*d+';','asg':'return '+'s->v+=a*b+('*d+'a'+')'*d+';','asgb':'return '+'s->b=(a+b)*('*d+'a'+')'*d+';','st':'return ('+'s->n->v?a:('*d+'gb.c[2]'+')'*d+');','neg':'return '+'-~!'*d+'a;','cast':'return '+'(char)(double)'*d+'a;','casti':'return '+'(__int128)(long double)'*d+'a;','idiv':'return '+'a/(b|1)%('*d+'a'+'|1)'*d+';','u2d':'return '+'(unsigned long)(double)('*d+'a'+')'*d+';','inc':'return '+'s->v+++('*d+'s->v++'+')'*d+';','sh':'return '+'(a<<b)-('*d+'a'+')'*d+';','ptr':'return '+'(s->n+a)-(s->n+('*d+'a'+'))'*d+';','vol':'return '+'vv-('*d+'vv'+')'*d+';','and':'return '+'a&&(b||('*d+'a'+'))'*d+';'}
from concurrent.futures import ThreadPoolExecutor
def best(k):
    lo=0;res=None
    for d in(8,12,14,16,20,24,28,31,40,48,56,62,64,90,120,127,150,200,250):
        n=f'N{k}{d}'; src=P+''.join(fn(i,q,A,forms(d)[k],'') for i,q in enumerate(fills)); open(f'u/{n}.c','w').write(src)
        r=run((n,0x21))
        if r[3]: break
        res=(d,max(r[2],res[1] if res else 0))
    return k,res
with ThreadPoolExecutor(4) as ex: L=list(ex.map(best,forms(1)))
for k,r in sorted(L,key=lambda x:-(x[1] or(0,0))[1]): print(k,'deepest accepted',r)
