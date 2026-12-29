# specvec.py CC OPT: a vector_size at every position of a specifier list, for all mixes of up to four words in up to six orders, by place. Verdict and size against clang.
import subprocess,sys,itertools,random,tempfile,shutil
from concurrent.futures import ThreadPoolExecutor
random.seed(5573); A='__attribute__((vector_size(16)))'; D=tempfile.mkdtemp(dir='/dev/shm')
W=['int','char','short','long','long','unsigned','signed','float','double','_Bool','void','const','volatile','T','__typeof__(k)','struct S','enum E','__extension__','_Complex','__int128','_Atomic']
P={'file':'%L x;\nint n(void) { return sizeof(x); }','block':'int n(void) { %L x; return sizeof(x); }','typedef':'typedef %L x;\nint n(void) { return sizeof(x); }','member':'struct M { %L x; };\nint n(void) { return sizeof(struct M); }',
'param':'int n(%L x) { return sizeof(x); }','name':'int n(void) { return sizeof(%L); }','cast ptr':'int n(void) { return sizeof(*(%L *)0); }','static':'static %L x;\nint n(void) { return sizeof(x); }'}
seen=set()
B=['int','char','short','long','unsigned','signed','float','double','T','__typeof__(k)','struct S','enum E','__int128','_Bool','void','unsigned char','signed char','unsigned short','unsigned int','unsigned long','long long','long long unsigned','long int','long long int','short int unsigned','signed long long int','__int128 unsigned','long double','_Complex double','T','const T']
for b in B:
    for q in ([],['const'],['volatile'],['const','volatile'],['_Atomic'],['const','const']):
        w=(b.split() if b not in('struct S','enum E') else [b])+q
        for _ in range(8):
            random.shuffle(w); at=random.randrange(len(w)+1); o=w[:at]+[A]+w[at:]
            if random.random()<0.08: o.insert(random.randrange(len(o)+1),random.choice([A,'__attribute__((aligned(32)))','__attribute__((unused))']))
            seen.add(' '.join(o))
L=sorted(seen); C=[(l,p) for l in L for p in random.sample(list(P),3)]
def f(i):
    l,p=C[i]; s='%s/%d.c'%(D,i); t='typedef int T; int k; struct S { int a; }; enum E { E0 };\n'+P[p].replace('%L',l)+'\n'; open(s,'w').write(t); v=[]
    for c in (['clang'],[sys.argv[1]],[sys.argv[2],'-O2'],[sys.argv[3]]):
        o=s[:-2]+'.o'; r=subprocess.run(c+['-w','-c',s,'-o',o],capture_output=True,text=True)
        if r.returncode: v.append('refused' if r.returncode==1 else 'abnormal'); continue
        d=subprocess.run(['llvm-objdump','-d','--no-show-raw-insn',o],capture_output=True,text=True).stdout
        import re
        m=[x for x in re.findall(r'mov[lq]?\s+\$(0x[0-9a-f]+|\d+), %[er]ax',d)]; v.append(int(m[-1],0) if m else 0)
    return v
with ThreadPoolExecutor(4) as ex: R=list(ex.map(f,range(len(C))))
n={}
for (l,p),v in zip(C,R):
    for w,x in zip(('cc','opt','before'),v[1:]):
        k='same' if x==v[0] else 'clang refuses' if v[0]=='refused' else 'we refuse' if x=='refused' else 'value'; n[(w,k)]=n.get((w,k),0)+1
        if k!='same' and n[(w,k)]<=6: print(w,k,p,'|',l.replace(A,'V'),'|',v)
print(len(C),sum(v[0]=='refused' for v in R),'refused by clang',n); shutil.rmtree(D)
