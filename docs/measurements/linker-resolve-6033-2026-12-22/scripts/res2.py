import subprocess,re,random,sys,os,json,time
D=os.path.expanduser("~/buster-fast-bench/6033-claude"); os.chdir(D); inp,secs,out=sys.argv[1],float(sys.argv[2]),sys.argv[3]
G="/usr/lib/gcc/x86_64-pc-linux-gnu/16"; L="/usr/lib64"; I=f"{D}/inputs/{inp}/"
objs=[I+f"s{i}.o" for i in range(512)] if inp=="synth_o" else [I+f"u{i}.o" for i in range(128)]
libs=["-lgcc","--as-needed","-lgcc_s","--no-as-needed","-lc"]
if inp!="synth_o": libs=["-lstdc++","-lm","-lgcc_s","-lgcc","-lc"]
O=f"/dev/shm/6033-claude/{inp}"; os.makedirs(O,exist_ok=True)
A=["--hash-style=gnu","--build-id","--eh-frame-hdr","-m","elf_x86_64","-pie","-dynamic-linker","/lib64/ld-linux-x86-64.so.2",L+"/Scrt1.o",L+"/crti.o",G+"/crtbeginS.o","-L"+G,"-L"+L]+objs+[I+"main.o"]+libs+[G+"/crtendS.o",L+"/crtn.o","--time"]
M={"1t":(["taskset","-c","2"],["--lanes","1"]),"mt":([],[]),"cores":(["taskset","-c","0-7"],[])}
C=[(b+p,m) for b in("old","oldv","head","headz","headi","headw") for p in("0","16","32","48") for m in("1t",)]
f=open(out,"w"); end=time.time()+secs; r=-1
while time.time()<end:
    r+=1; random.Random(r).shuffle(C)
    for b,m in C:
        p=subprocess.run(M[m][0]+["bin2/"+b]+M[m][1]+A+["-o",f"{O}/{b}"],capture_output=True,text=True)
        if p.returncode: sys.exit(p.stderr[-400:])
        x=re.search(r"  resolve\s+([\d.]+) ms(.*)",p.stderr); t=re.search(r"link-foreign: ([\d.]+) ms",p.stderr)
        d={k:float(v) for k,v in re.findall(r"([a-z+]+) ([\d.]+)",x[2])}; d["all"]=float(x[1]); d["link"]=float(t[1])
        if r>0: f.write(json.dumps([r,b,m,d])+"\n")
print(inp,"rounds",r)
