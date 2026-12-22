# lists.py DIR: one linkbench list per input: main and this PR at four 16-byte offsets, on one lane (CPU 2) and on default lanes.
import sys
T=sys.argv[1]; I=T+"/inputs"
G="/usr/lib64/gcc/x86_64-pc-linux-gnu/16"; L="/usr/lib64"
S=["-L"+G,"-L"+L,"-L/lib/../lib64","-L/lib","-L/usr/lib"]
C=["--hash-style=gnu","--build-id","--eh-frame-hdr","-m","elf_x86_64"]
CL="-lgcc --as-needed -lgcc_s --no-as-needed -lc -lgcc --as-needed -lgcc_s --no-as-needed".split()
XL="-lstdc++ -lm -lgcc_s -lgcc -lc -lgcc_s -lgcc".split()
pie=lambda o,l:C+["-pie","-dynamic-linker","/lib64/ld-linux-x86-64.so.2",L+"/Scrt1.o",L+"/crti.o",G+"/crtbeginS.o"]+S+o+l+[G+"/crtendS.o",L+"/crtn.o"]
static=lambda o,l:C+["-static",L+"/crt1.o",L+"/crti.o",G+"/crtbeginT.o"]+S+o+l+["--start-group","-lgcc","-lgcc_eh","-lc","--end-group",G+"/crtend.o",L+"/crtn.o"]
units=lambda d,p,n:["%s/%s/%s%d.o"%(I,d,p,i) for i in range(n)]+["%s/%s/main.o"%(I,d)]
own=[I+"/buster_self/"+w for w in open(T+"/buster-link-command.txt").read().split() if w.endswith(".o")]
inputs={"synth_o":pie(units("synth_o","s",512),CL),"synthcpp_o":pie(units("synthcpp_o","u",128),XL),
 "buster_self":static(own,"--push-state --as-needed -lm --pop-state -ldl".split()),"hello_static":static([I+"/hello/hello.o"],[])}
for name,line in inputs.items():
    for mode,cpu,lanes in(("1t","2",["--lanes","1"]),("mt","all",[])):
        with open("%s/lists/%s.%s.list"%(T,name,mode),"w") as f:
            for n in("0","16","32","48"):
                for b in("fmain","fhead"):
                    f.write("\t".join([b+n,cpu,T,T+"/bin/"+b+n]+lanes+["-o","/dev/shm/5987-claude/%s%s.out"%(b,n)]+line)+"\n")
