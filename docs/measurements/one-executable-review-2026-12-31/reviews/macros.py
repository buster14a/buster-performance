# The predefined macros of buster-cc and buster-opt at -O0 for each option of OPTS that both take, beside clang's.
# python3 macros.py BUSTER-CC BUSTER-OPT, in a directory with opts.txt: the options of wf_cli_take, one a line (compiler/cli.c)
import subprocess,sys,os
cc,opt=sys.argv[1],sys.argv[2]
flags=[l.strip() for l in open("opts.txt")]
fix={"-mtune=":"-mtune=znver5","-fdiagnostics-":"-fdiagnostics-color=never","-fmessage-length=":"-fmessage-length=0","-fdebug-prefix-map=":"-fdebug-prefix-map=/a=/b","-fno-builtin-":"-fno-builtin-memcpy"}
flags=[fix.get(f,f) for f in flags]
flags+=["-O2 -O0","-fno-math-errno","-ffast-math","-fno-fast-math","-ffp-contract=off","-ffp-contract=on","-ffp-contract=fast","-ffreestanding","-pthread","-mcx16","-mno-cx16","-fPIC","-fpic","-msse3","-mavx2","-mno-avx","-mbmi2","-mpopcnt","-std=c11","-std=gnu17","-std=c17","-funsigned-char","-g1","-g2","-g3","-ggdb","-gdwarf-5","-gline-tables-only","-g0","-march=x86-64","-mno-red-zone","-mfma","-Wall","-w","-fhosted","-fexceptions"]
def run(a): return subprocess.run(a,capture_output=True,text=True)
names=set()
for f in flags+["-O2","-Os","-march=znver5"]:
    r=run(["clang","-dM","-E","-x","c","/dev/null","-target","x86_64-linux-gnu"]+f.split())
    for l in r.stdout.splitlines():
        n=l.split()[1]
        if "(" not in n: names.add(n)
names=sorted(names)
open("m.c","w").write("#define S1(x) #x\n#define S(x) S1(x)\n"+"".join(f"#ifdef {n}\nconst char v_{n}[] = S({n});\n#endif\n" for n in names))
def macros(tool,f,lvl="-O0"):
    if os.path.exists("m.o"): os.remove("m.o")
    r=run([tool,lvl]+f.split()+["-w","-c","m.c","-o","m.o"])
    if not os.path.exists("m.o"): return None,(r.stderr or r.stdout).strip().splitlines()[0][:110] if (r.stderr or r.stdout) else "?"
    syms={}
    data=open("m.o","rb").read()
    t=run(["llvm-readelf","-s","-S","-W","m.o"]).stdout
    secs={}
    for l in t.splitlines():
        p=l.replace("[ ","[").split()
        if p and p[0].startswith("[") and p[0][1:-1].isdigit() and len(p)>5: secs[p[0][1:-1]]=int(p[4],16)
        if len(p)==8 and p[7].startswith("v_"): 
            o=secs[p[6]]+int(p[1],16); syms[p[7][2:]]=data[o:o+int(p[2])-1].decode()
    return syms,""
base={}
for t in ("clang",cc,opt): base[t]=macros(t,"")[0]
print("without options: cc==opt",base[cc]==base[opt],"| cc vs clang:",{k:(base[cc].get(k),base["clang"].get(k)) for k in names if base[cc].get(k)!=base["clang"].get(k)})
known=set(k for k in names if base[cc].get(k)!=base["clang"].get(k))
for f in flags:
    a,ea=macros(cc,f); b,eb=macros(opt,f); c,ec=macros("clang",f)
    if a is None and b is None: continue
    if a is None or b is None: print(f"{f:28} only one takes it: cc {'refuses' if a is None else 'takes'} | opt {'refuses: '+eb if b is None else 'takes'}"); continue
    d={k:(a.get(k),b.get(k),(c or {}).get(k)) for k in names if a.get(k)!=b.get(k)}
    if d: print(f"{f:28} cc/opt/clang differ:",d)
