import subprocess,sys,collections,concurrent.futures as cf
S='/tmp/claude-0/s/044765836380/scratchpad'; D=sys.argv[1] if len(sys.argv)>1 else S+'/dev0'; W=S+'/av'
pre='''int printf(const char*, ...); typedef int N __attribute__((vector_size(16))); typedef float F __attribute__((vector_size(16))); typedef int H __attribute__((vector_size(8))); typedef int M __attribute__((vector_size(32))); struct S { int a, b; }; typedef _Atomic N AN; typedef _Atomic H AH; typedef _Atomic struct S AS; typedef _Complex float C;
__attribute__((noinline)) int tn(N x) { return x[0] + 10 * x[3]; } __attribute__((noinline)) int tf(F x) { return (int)(x[0] * 2); } __attribute__((noinline)) int ti(int x) { return x; } __attribute__((noinline)) int tl(long x) { return (int)x; } __attribute__((noinline)) int ts(struct S s) { return s.a * 3 + s.b; } __attribute__((noinline)) int th(H x) { return x[0] + 5 * x[1]; } __attribute__((noinline)) int td(double x) { return (int)x; } int va(int, ...); static inline __attribute__((always_inline)) int an(N x) { return x[1] + x[2]; } static inline __attribute__((always_inline)) int ai(int x) { return x; }
AN gan; AH gah; AS gas; _Atomic int gai = 11; _Atomic(C) gac; struct Q { char k; AN n; AH h; AS s; _Atomic long l; } gq;
'''
vals=['gan','an1','q->n','gah','ah1','q->h','gas','as1','q->s','gai','q->l','gac','*pan','n','f','h','s','i','m','(gan)','gan + n','(N)gan','(long)gah','(H)q->l','({ gan; })','(i ? gan : n)','(i ? n : gan)','(0, gan)']
ctx=['return tn(@);','return tf(@);','return ti(@);','return tl(@);','return ts(@);','return th(@);','return td(@);','return an(@);','return ai(@);','int (*fp)(N) = tn; return fp(@);','int (*fp)(int) = ti; return fp(@);',
'N z = @; return z[0] + z[3];','AN z = @; return tn(z);','N z = { @ }; return z[0] + z[3];','AN z; z = @; return tn(z);','gan = @; return tn(gan);','q->n = @; return tn(q->n);','q->h = @; return th(q->h);','AH z = @; return th(z);','H z = @; return z[1];','F z = @; return (int)z[1];','struct S z = @; return z.a + z.b;','AS z = @; return ts(z);','q->s = @; return ts(q->s);','int z = @; return z;','long z = @; return (int)z;','_Atomic long z = @; return (int)z;','q->l = @; return (int)q->l;','struct Q z = { 1, @ }; return tn(z.n);','struct Q z = { .h = @ }; return th(z.h);','struct Q z = { .s = @ }; return ts(z.s);','AN z[2] = { n, @ }; return tn(z[1]);','n = @; return tn(n);','n += @; return tn(n);','h = i ? @ : h; return th(h);','n = i ? n : @; return tn(n);','static AN z; z = @; return tn(z);','return ((N)@)[1];','return ((int*)p)[@];','N rr = @; return rr[i];','if (@) return 1; return 2;','return !@;','M z = @; return z[0];']
rows=[(c,v) for c in ctx for v in vals]
def one(i):
    c,v=rows[i]; n=f'{W}/a{i}'
    open(n+'.c','w').write(pre+f'__attribute__((noinline)) int f(N n, F f, H h, struct S s, M m, int i, struct Q* q, AN* pan, int* p) {{ AN an1; AH ah1; AS as1; an1 = (N){{ 1, 2, 3, 4 }}; ah1 = (H){{ 5, 6 }}; as1 = (struct S){{ 3, 4 }}; (void)an1; (void)ah1; (void)as1; {c.replace("@",v)} }}\nint main(void) {{ int a[16] = {{0}}; AN x; x = (N){{ 4, 3, 2, 1 }}; gan = (N){{ 5, 6, 7, 8 }}; gah = (H){{ 3, 4 }}; gas = (struct S){{ 7, 9 }}; gac = 6.0f; gq.k = 1; gq.n = (N){{ 1, 2, 3, 4 }}; gq.h = (H){{ 8, 9 }}; gq.s = (struct S){{ 2, 3 }}; gq.l = 70; printf("%d\\n", f((N){{ 1, 2, 3, 4 }}, (F){{ 1, 2, 3, 4 }}, (H){{ 7, 8 }}, (struct S){{ 1, 2 }}, (M){{ 9 }}, 1, &gq, &x, a)); return 0; }}\n')
    r=[]
    for k,cmd in enumerate((['clang','-w','-std=gnu17','-O0'],['gcc','-w','-std=gnu17'],[S+'/devm/buster-cc'],[D+'/buster-cc'],[D+'/buster-opt','--wf-opt','-O2'])):
        o=f'{n}.{k}'; x=subprocess.run(cmd+['-c',n+'.c','-o',o+'.o'],capture_output=True,text=True)
        if x.returncode: r.append(('REF' if x.returncode==1 else f'EXIT{x.returncode}', next((l for l in x.stderr.split('\n') if 'error' in l),'')[-90:])); continue
        y=subprocess.run(['clang','-no-pie',o+'.o','-o',o,'-latomic'],capture_output=True,text=True)
        if y.returncode: r.append(('LINK',y.stderr[-80:])); continue
        z=subprocess.run([o],capture_output=True,text=True,timeout=20); r.append((z.stdout.strip() if z.returncode==0 else f'CRASH{z.returncode}',''))
    return i,r
T=collections.Counter(); bad=[]
with cf.ThreadPoolExecutor(6) as e:
    for i,r in e.map(one,range(len(rows))):
        a=[x[0] for x in r]
        for k,w in ((2,'main'),(3,'cc'),(4,'opt')): T[w,'same' if a[k]==a[0] else 'refuses' if a[k]=='REF' else 'takes' if a[0]=='REF' else 'WRONG']+=1
        if a[3]!=a[0] or a[4]!=a[0]: bad.append((rows[i],a,r[3][1] or r[4][1]))
print(len(rows),dict(T))
g=collections.defaultdict(list)
for (c,v),a,m in bad: g[c,tuple('REF' if x=='REF' else 'val' for x in a),m[-60:]].append(v+(':'+'/'.join(a[k] for k in(0,3,4)) if 'REF' not in(a[0],a[3]) else ''))
for (c,a,m),vs in g.items(): print(' '.join(a),'|',c,'|',', '.join(vs),'|',m)
