import subprocess,re,random,json,time,os,sys
T=os.path.expanduser("~/buster-fast-bench/6033-claude"); i=sys.argv[1]; D=f"/dev/shm/6033-claude/v.{i}"; os.makedirs(D,exist_ok=True); os.chdir(T)
b=[l.rstrip("\n").split("\t") for l in open(f"lists/{i}.h6.list") if l.startswith("fmain0_mt\t")][0]
V=[(v,f"{T}/{d}/{f}{n}") for v,d,f in(("old","bin2","old"),("oldv","bin2","oldv"),("main","bin2","head"),("ver","bin3","ver"),("new","bin3","new"),("fold","bin4","fold"),("vfold","bin4","vfold"),("both","bin4","both"),("headw","bin2","headw")) for n in(0,32)]
for v,p in V: assert os.path.exists(p),p
O=[f"{D}/o{k}" for k in range(len(V))]; f=open(f"results/var.{sys.argv[2]}.jsonl","w"); end=time.time()+98; r=-1; R=random.Random(int(sys.argv[2]))
while time.time()<end:
    r+=1; R.shuffle(V); R.shuffle(O)
    for (v,p),o in zip(V,O):
        a=[p]+b[4:]; a[a.index("-o")+1]=o; q=subprocess.run(a+["--time"],capture_output=True,text=True); assert q.returncode==0,q.stderr[-300:]
        d={"total":float(re.search(r"link-foreign: ([\d.]+) ms",q.stderr)[1])}
        for x in re.finditer(r"^  (\S+)\s+([\d.]+) ms(.*)$",q.stderr,re.M):
            for k,z in re.findall(r"([a-z+]+) ([\d.]+)",x[3]): d[x[1]+"."+k]=float(z)
        if r: f.write(json.dumps([r,v,d])+"\n")
print("rounds",r)
