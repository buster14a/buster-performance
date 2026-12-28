import subprocess,sys,os,itertools,concurrent.futures as cf
S=os.path.dirname(os.path.abspath(__file__)); D=S+'/cross'; os.makedirs(D,exist_ok=True)
B=os.environ.get('BDIR',S+'/dev0')
T={'int':4,'char':1,'short':2,'long':8,'float':4,'double':8,'unsigned char':1,'long long':8}
sizes=[4,8,16,32,64,128,256]
pos={
 'sfx':lambda t,n,z:f'{t} {n} __attribute__((vector_size({z})))',
 'mid':lambda t,n,z:f'{t} __attribute__((vector_size({z}))) {n}',
 'pre':lambda t,n,z:f'__attribute__((vector_size({z}))) {t} {n}',
 'expr':lambda t,n,z:f'{t} __attribute__((__vector_size__({z}/2+{z}/2))) {n}',
 'join':lambda t,n,z:f'{t} __attribute__((may_alias, vector_size({z}))) {n}',
}
units=[]
i=0
callee=[];caller=[];mainc=[]
for t,es in T.items():
    for z in sizes:
        if z<es or z//es<1: continue
        for pn,p in pos.items():
            if z in (32,64) and os.environ.get('NOWIDE'): continue
            i+=1
            nl=z//es
            V=p(t,'',z) if pn!='sfx' else f'{t} __attribute__((vector_size({z})))'
            ret=pos['mid'](t,f'r{i}',z)
            sig=f'{ret}(int k, {p(t,"a",z)}, double d, {p(t,"b",z)}, long w)'
            proto=f'{ret}(int, {V}, double, {V}, long);' if pn!='sfx' else f'{ret}(int k, {p(t,"a",z)}, double d, {p(t,"b",z)}, long w);'
            callee.append(f'{sig} {{ {pos["mid"](t,"x",z)} = a + b; x[{nl-1}] += ({t})(k + w + (int)d); return x; }}')
            caller.append(f'{proto}\nint c{i}(void) {{ {p(t,"a",z)}, b __attribute__((unused)); {p(t,"y",z)}; int s = 0; for (int q = 0; q < {nl}; q++) {{ a[q] = ({t})(q % 50 + 1); y[q] = ({t})(q % 30); }} {pos["mid"](t,"r",z)} = r{i}(3, a, 2.0, y, 4); for (int q = 0; q < {nl}; q++) s = s * 7 + (int)r[q]; return s; }}'.replace(', b __attribute__((unused))',''))
            mainc.append(i)
callee_s='\n'.join(callee)+'\n'; caller_s='\n'.join(caller)+'\n'
main_s='int printf(const char*,...); int setvbuf(void*,char*,int,unsigned long); extern void*stdout;\n'+''.join(f'int c{k}(void);' for k in mainc)+'\nint main(void){setvbuf(stdout,0,2,0);'+''.join(f'printf("{k} %d\\n",c{k}());' for k in mainc)+'return 0;}\n'
open(D+'/callee.c','w').write(callee_s); open(D+'/caller.c','w').write(caller_s); open(D+'/main.c','w').write(main_s)
cc={'clang':['clang','-w','-std=gnu17','-O0','-c'],'gcc':['gcc','-w','-Wno-psabi','-std=gnu17','-O0','-c'],'cc':[B+'/buster-cc','-c'],'opt':[B+'/buster-opt','--wf-opt','-O2','-c']}
def c(w,f):
    r=subprocess.run(cc[w]+[f'{D}/{f}.c','-o',f'{D}/{f}.{w}.o'],capture_output=True,text=True)
    return w,f,r.returncode,r.stderr[-600:]
with cf.ThreadPoolExecutor(4) as ex:
    for w,f,rc,e in ex.map(lambda a:c(*a),[(w,f) for w in cc for f in('callee','caller')]):
        if rc: print('COMPILE',w,f,rc,e)
subprocess.run(['clang','-c',D+'/main.c','-o',D+'/main.o'],check=True)
def run(a,b):
    x=f'{D}/x.{a}.{b}'
    r=subprocess.run(['clang','-no-pie',D+'/main.o',f'{D}/caller.{a}.o',f'{D}/callee.{b}.o','-o',x],capture_output=True,text=True)
    if r.returncode: return ['LINK '+r.stderr[:200]]
    r=subprocess.run([x],capture_output=True,text=True); return r.stdout.splitlines()+([f'rc {r.returncode}'] if r.returncode else [])
ref=run('clang','clang')
print('functions',len(ref))
for a in cc:
    for b in cc:
        o=run(a,b); bad=[(x,y) for x,y in itertools.zip_longest(ref,o) if x!=y]
        print(a,'->',b,'bad',len(bad),bad[:3])
