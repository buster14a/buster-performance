import subprocess,collections,concurrent.futures as cf
S='/tmp/claude-0/s/044765836380/scratchpad'; W=S+'/si'
pre='typedef int N __attribute__((vector_size(16))); typedef float F __attribute__((vector_size(16))); typedef int H __attribute__((vector_size(8))); typedef double D1 __attribute__((vector_size(8))); struct S { int a, b; }; struct Q { int k; N n; long l; }; union U { int i; N n; };\n'
T=['N','F','H','int','long','__int128','double','float','struct S','_Bool','int*','_Complex float','long double','char']
V=['5','0','2.5','(N){1,2,3,4}','(F){1,2,3,4}','(H){1,2}','(N)(F){1,2,3,4}','{1,2,3,4}','{1}','(struct S){1,2}','(long)(H){1,2}','(H)5L','(__int128)(N){1}','(N)(__int128)7','-(N){1,2,3,4}','(N){1,2,3,4} + 1','(N){1,2,3,4} + (N){1}','{ (N){1,2,3,4} }','{ (H){1,2} }','{ 1.5 }','1 ? (N){1,2,3,4} : (N){5}','1 ? (N){1} : 2','(N){1,2,3,4}[2]','2.0f','1.0i','"abc"','(N){1} == (N){1}','~(F){1}','!(N){1}','(N){1} && 1','(N){1} << 1','(N){1} + 2.5','(F){1} * 2.0','(F){1} * 0.1','0.25 - (F){1}','(N){1} + 1L','(N){1} + 5000000000','(N){1} & 0x80000000','(N){1} + (H){1}','(N){1} + (F){1}','(F){1} | 1','3 - (N){1}','(N){7} / 2','(F){1} < 0.5','(F){1} < 0.1','(N){1} << 40L','1 << (N){1}','(N){1} == 1.0f','(F){1} + 16777217','(H){1} * 3 + 200']
P=['%s z = %s;','static %s z = %s;','struct { char c; %s m; } z = { 1, %s };','struct { char c; %s m; } z = { .m = %s };','%s z[2] = { %s };','%s z[2] = { [1] = %s };']
rows=[(t,v,p) for t in T for v in V for p in P]
def one(i):
    t,v,p=rows[i]; n=f'{W}/s{i}'
    d=p%(t,v)
    src=pre+d+'\nint printf(const char*, ...); int main(void) { const unsigned char* p = (const unsigned char*)&z; for (unsigned i = 0; i < sizeof z; i += 1) printf("%02x", p[i]); printf("\\n"); return 0; }\n'
    if t in('int*',): src=src.replace('p[i]','(p[i] != 0)')
    open(n+'.c','w').write(src); r=[]
    for k,c in enumerate((['clang','-w','-std=gnu17'],['gcc','-w','-std=gnu17'],[S+'/devm/buster-cc'],[S+'/dev0/buster-cc'],[S+'/dev0/buster-opt','--wf-opt','-O2'])):
        x=subprocess.run(c+['-c',n+'.c','-o',f'{n}.{k}.o'],capture_output=True,text=True)
        if x.returncode: r.append(('REF' if x.returncode==1 else 'CRASH',next((l for l in x.stderr.split('\n') if 'error' in l),'').split('error:')[-1][:80])); continue
        y=subprocess.run(['clang','-no-pie',f'{n}.{k}.o','-o',f'{n}.{k}'],capture_output=True,text=True); z=subprocess.run([f'{n}.{k}'],capture_output=True,text=True) if y.returncode==0 else None
        r.append((z.stdout.strip() if z else 'LINK',''))
    return i,r
C=collections.Counter(); g=collections.defaultdict(list)
with cf.ThreadPoolExecutor(6) as e:
    for i,r in e.map(one,range(len(rows))):
        a=[x[0] for x in r]; o=('ok' if a[0]!='REF' else 'ref')
        for k,w in((2,'main'),(3,'cc'),(4,'opt')): C[w,'same' if a[k]==a[0] else 'refuses' if a[k]=='REF' else 'takes' if o=='ref' else 'WRONG']+=1
        if a[3]!=a[0] or a[4]!=a[0]: g[('REF' if a[0]=='REF' else 'val','REF' if a[1]=='REF' else 'val' if a[1]==a[0] or a[0]=='REF' else 'other','m:'+('REF' if a[2]=='REF' else 'val'),'REF' if a[3]=='REF' else a[3] if a[3] in('CRASH','LINK') else 'val' if a[0]=='REF' else 'WRONG'),rows[i][0],r[3][1][:60]].append(rows[i][1]+' @'+str(P.index(rows[i][2])))
print(len(rows),dict(C))
for (a,t,m),v in sorted(g.items(),key=lambda x:x[0]): print(' '.join(a),'|',t,'|',m,'|',', '.join(v)[:420])
