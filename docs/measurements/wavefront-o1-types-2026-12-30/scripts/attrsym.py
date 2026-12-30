# attrsym.py MAIN NEW: attributes on declarations inside a function, and what follows them: the symbols of both optimizers' objects and buster-cc's
import subprocess,sys,collections,re
from concurrent.futures import ThreadPoolExecutor
M,N=sys.argv[1:3]
src=open('/tmp/claude-0/s/848741719886/scratchpad/slo1/attrgen.py').read(); ns={}
exec('\n'.join(l for l in src.split('\n') if l.startswith('AT=')),ns); AT=ns['AT']+['alias("target")','ifunc("target")','weak, alias("target")','weakref("target")','section(".s1"), alias("target")','tls_model("local-exec")','constructor','destructor','naked','target("avx2")','optnone','noipa','symver("a@b")']
D={'fn':'extern int ext(int) ATT; return ext(x);','fnfront':'ATT int ext(int); return ext(x);','fntwo':'int ext(int) ATT, exu(int); return ext(x) + exu(x);','obj':'extern int eo ATT; return eo + x;','objfront':'extern ATT int eo; return eo + x;','static':'static int so ATT = 4; return so++ + x;','auto':'int v ATT = 5; return v + x;','ptr':'int (*p)(int) ATT = target; return p(x);'}
TAIL='\nint after(int x);\nextern int afterobj;\nint use(int x) { extern int inner(int); return after(x) + afterobj + inner(x); }\nint defined = 3;\n'
def syms(o):
    t=subprocess.run(['readelf','-sSWr',o],capture_output=True,text=True).stdout; r=set()
    for l in t.split('\n'):
        m=re.match(r'\s*\d+: \S+\s+(\d+)\s+(\S+)\s+(\S+)\s+(\S+)\s+(\S+)\s*(\S*)',l)
        if m and m[2]!='SECTION' and m[2]!='FILE': r.add(('-' if m[5]=='UND' and m[2] in('OBJECT','NOTYPE') else m[2],m[3],m[4],'UND' if m[5]=='UND' else 'def',m[6])) if m[3]!='LOCAL' else None
        m=re.match(r'\s*\[\s*\d+\] (\.s1|\.mysec|\.init_array|\.fini_array)',l)
        if m: r.add(('SEC',m[1]))
    return frozenset(r)
def one(t):
    i,a,d=t; n='/dev/shm/as.%d'%i; open(n+'.c','w').write('int target(int x) { return x + 1; }\nint user(int x) { '+D[d].replace('ATT','__attribute__((%s))'%a)+' }'+TAIL); r={}
    for k,c in (('clang',['clang','-O0','-w']),('mcc',[M+'/buster-cc','-w']),('ncc',[N+'/buster-cc','-w']),('m1',[M+'/buster-opt','-O1','-w']),('m2',[M+'/buster-opt','-O2','-w']),('n1',[N+'/buster-opt','-O1','-w']),('n2',[N+'/buster-opt','-O2','-w'])):
        x=subprocess.run([*c,'-c',n+'.c','-o',n+'.o'],capture_output=True,text=True)
        r[k]=('refused',x.stderr.split('error: ')[-1].split('\n')[0][:80]) if x.returncode else syms(n+'.o')
    subprocess.run(['rm','-f',n+'.c',n+'.o']); return a,d,r
c=collections.Counter()
with ThreadPoolExecutor(4) as ex:
    for a,d,r in ex.map(one,[(i,*x) for i,x in enumerate([(a,d) for a in AT for d in D])]):
        c['cells']+=1
        for x,y in (('mcc','ncc'),('m1','n1'),('m2','n2'),('ncc','n2')):
            if r[x]!=r[y]:
                c[x+' '+y]+=1
                f=lambda v:v if isinstance(v,tuple) else sorted(v)
                if c[x+' '+y]<9: print(x,y,'|',a,'|',d,'|',f(r[x]) if isinstance(r[x],tuple) else sorted(r[x]-r[y]) if not isinstance(r[y],tuple) else 'ok','|',f(r[y]) if isinstance(r[y],tuple) else sorted(r[y]-r[x]) if not isinstance(r[x],tuple) else 'ok')
print(dict(c))
