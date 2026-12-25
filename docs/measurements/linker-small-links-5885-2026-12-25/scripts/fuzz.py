# random option lines through two linkers: exit status, messages and output have to be the same
import random,subprocess,os,sys,hashlib,concurrent.futures as cf,re
A,B,N,SEED=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
D=os.path.abspath("opt/fz"); H=os.path.abspath("hp/hello.o")
src=open("/home/user/buster/src/buster/compiler/linker_options.c").read(); m=src[src.index("#define BUSTER_LINKER_LONG_NAMES"):]; m=m[:m.index("\n\n")]
longs=re.findall(r'NAME\("([^"]+)"\)',m)
text=src+open("/home/user/buster/src/buster/compiler/foreign_driver.c").read()+open("/home/user/buster/src/buster/compiler/foreign.c").read()
spelled=sorted(set(re.findall(r'"(--?[A-Za-z][A-Za-z0-9_=.+:/-]*)"',text)))
bad=("--daemon","--stop","--ping","--socket","--entries","-o","--output","-T","--script","--time","-Map","--Map","--print-map","--cref")
spelled=[s for s in spelled if not s.startswith(bad)]
values=["","1","2","elf_x86_64","binary","main","foo","/tmp","c","gnu","sha1","0x1000","relro","now","none","=","-lc","--as-needed"]
base=open("hp/line","rb").read().decode().split()
os.environ.pop("BUSTER_LD_SOCKET",None)
def word(r):
    k=r.random()
    if k<.35: w=r.choice(spelled)
    elif k<.65: w=r.choice(("-","--"))+r.choice(longs)
    elif k<.8: w=r.choice(("-lc","-l:libc.so.6","-lm","-lnothing","-L/tmp","-L","-l","-l=","-lanes","-lanes=2","-lane","-lanesx","-Lanes","-u","-ufoo","-","--","-uL","-La","--as-neededx","--no-as-needed=1","--as-needed","-as-needed","-no-as-needed",H,"nofile.o","=x","-=x","-rpath","-e","-emain"))
    else: w=r.choice(("-","--"))+"".join(r.choice("abdelnorstuLlOz-=") for _ in range(r.randint(1,26)))
    if r.random()<.2: w+="="+r.choice(values)
    return [w]+([r.choice(values)] if r.random()<.25 else [])
def one(s):
    r=random.Random(s); line=list(base)
    for _ in range(r.randint(1,4)):
        at=r.choice((r.randint(0,len(line)),len(line),0)); line[at:at]=word(r)
    # keep every output in the run's own directory
    res=[]
    for b in(A,B):
        d=f"{D}/{s}"; os.makedirs(d,exist_ok=True); 
        for f in os.listdir(d): os.unlink(f"{d}/{f}")
        try: p=subprocess.run([b]+[H if w=="hello.o" else w for w in line],cwd=d,capture_output=True,timeout=20); st=p.returncode; e=p.stdout+b"|"+p.stderr
        except subprocess.TimeoutExpired: st="timeout"; e=b""
        files={f:hashlib.sha256(open(f"{d}/{f}","rb").read()).hexdigest() for f in sorted(os.listdir(d))}
        res.append((st,re.sub(rb"\d+\.\d+ ms",b"T ms",e.replace(b.encode(),b"LD")),files))
    for f in os.listdir(d): os.unlink(f"{d}/{f}")
    os.rmdir(d)
    return res[0]==res[1],res[0][0],line,res
ok=c=0; bad=[]; st={}
with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
    for same,s,line,res in ex.map(one,range(SEED,SEED+N)):
        c+=1; st[s]=st.get(s,0)+1
        timed=any(w.lstrip("-").startswith("time") for w in line); st["timed"]=st.get("timed",0)+timed
        if not same and not timed: bad.append((line,res))
print(c,"lines, exit statuses",st,"differ:",len(bad)); 
for line,res in bad[:3]: print("  extra:"," ".join(w for w in line if w not in base)[:200],"\n    ",res[0][0],res[0][1][:160],"\n    ",res[1][0],res[1][1][:160])
