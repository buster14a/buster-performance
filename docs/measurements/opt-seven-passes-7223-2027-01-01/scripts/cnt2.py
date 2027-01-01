import subprocess,sys,re,os
def st(f):
    n=l=s=b=0
    for x in subprocess.run(["objdump","-d","-M","intel","--no-show-raw-insn",f],capture_output=True,text=True).stdout.split("\n"):
        m=re.match(r'\s+[0-9a-f]+:\s+(\S+)\s*(.*)',x)
        if not m or m.group(1)=="int3": continue
        n+=1; a=m.group(2); l+= "PTR [" in a and m.group(1)!="lea" and not re.match(r'\w+ PTR \[',a); s+=bool(re.search(r'\[r[bs]p[-+]',a)); b+=m.group(1)[0]=="j"
    t=int(subprocess.run(["size",f],capture_output=True,text=True).stdout.split("\n")[1].split()[0]); return n,l,s,b,t
for f in ("sqlite3.c.o","shell.c.o","lvm.c.o","ltable.c.o","lstrlib.c.o"):
    b=None
    for d in sys.argv[1:]:
        r=st(f"/dev/shm/{d}/{f}"); b=b or r
        print(f"{f:12} {d:10} insns {r[0]} ({r[0]/b[0]-1:+.2%}) loads {r[1]} ({r[1]/b[1]-1:+.1%}) stack {r[2]} ({r[2]/b[2]-1:+.1%}) jumps {r[3]} ({r[3]/b[3]-1:+.1%}) text {r[4]/b[4]-1:+.2%}")
