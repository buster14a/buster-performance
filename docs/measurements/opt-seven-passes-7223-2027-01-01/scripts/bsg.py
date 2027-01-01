# bsg.py BUILD FROM TO: sums of a value's bytes, shifted and masked, that are a byte swap or nearly one; buster-opt's results against clang's
import random,subprocess,sys,os
S="/tmp/claude-0/s/040322028272/scratchpad"; B=f"{S}/bin/{sys.argv[1]}"; T="/dev/shm/bsg"; os.makedirs(T,exist_ok=True); tot=0; sw=0; bad=0
for seed in range(int(sys.argv[2]),int(sys.argv[3])):
    r=random.Random(seed); fs=[]
    for i in range(200):
        n=r.choice([4,4,8]); ty="unsigned" if n==4 else "unsigned long"; sfx="u" if n==4 else "ul"; w=8*n
        pieces=[]   # (source byte, destination byte)
        for d in range(n): pieces.append((n-1-d,d))
        for _ in range(r.choice([0,0,1,1,2])):
            k=r.randrange(4); p=r.randrange(len(pieces))
            if k==0: pieces[p]=(r.randrange(n),pieces[p][1])
            elif k==1: pieces.append((r.randrange(n),r.randrange(n)))
            elif k==2 and len(pieces)>2: pieces.pop(p)
            else: pieces[p]=(pieces[p][0],r.randrange(n))
        r.shuffle(pieces)
        # merge pieces with one shift into one term now and then
        terms=[]
        while pieces:
            s,d=pieces.pop(); group=[(s,d)]
            if r.random()<.4:
                same=[q for q in pieces if q[1]-q[0]==d-s]
                for q in same: pieces.remove(q); group.append(q)
            sh=8*(d-s); mask=0
            for a,b in group: mask|=0xff<<(8*b)
            x="x" if r.random()>.02 else "y"
            full=(1<<w)-1
            if r.random()<.5:
                t=f"({x} << {sh})" if sh>0 else f"({x} >> {-sh})" if sh<0 else x
                lo=(full<<sh)&full if sh>0 else full>>-sh
                t=t if lo==mask and r.random()<.8 else f"({t} & {hex(mask)}{sfx})"
            else:
                sm=mask>>sh if sh>0 else mask<<-sh if sh<0 else mask
                t=f"({x} & {hex(sm)}{sfx})"; t=f"({t} << {sh})" if sh>0 else f"({t} >> {-sh})" if sh<0 else t
            terms.append(t)
        while len(terms)>1:
            a=terms.pop(r.randrange(len(terms))); b=terms.pop(r.randrange(len(terms))); t=f"({a} | {b})"
            if r.random()<.05: t=f"({t} & {hex(r.choice([(1<<w)-1,0xff00ff,0xffff]))}{sfx})"
            terms.append(t)
        fs.append((ty,terms[0]))
    src="#ifdef CALLER\n#define F(n) c_##n\n#else\n#define F(n) n\n#endif\n"+"".join(f"{t} F(f{i})({t} x, {t} y) {{ return {e}; }}\n" for i,(t,e) in enumerate(fs))
    src+="#ifdef CALLER\n#include <stdio.h>\n"+"".join(f"{t} f{i}({t}, {t});\n" for i,(t,e) in enumerate(fs))+"int main(void) { int bad = 0; static const unsigned long v[] = { 1, 0x0102030405060708, 0x8070605040302010, ~0ul, 0x1122334455667788, 0xff00, 0x123456789abcdef0 };\n for (int k = 0; k < 7; k++) { unsigned long a = v[k], b = v[(k + 3) % 7];\n"+"".join(f"  if (f{i}(a, b) != c_f{i}(a, b)) {{ bad++; printf(\"f{i} \"); }}\n" for i in range(len(fs)))+" } return bad != 0; }\n#endif\n"
    p=f"{T}/{seed}"; open(p+".c","w").write(src)
    subprocess.run([B,"--wf-opt","-O2","--opt-strict","--opt-verify","-w","-c",p+".c","-o",p+".o"],check=True); subprocess.run(["clang","-O1","-w","-DCALLER",p+".c",p+".o","-o",p+".x"],check=True)
    d=subprocess.run(["objdump","-d",p+".o"],capture_output=True,text=True).stdout; sw+=d.count("bswap"); tot+=len(fs)
    x=subprocess.run([p+".x"],capture_output=True,text=True)
    if x.returncode: bad+=1; print(seed,x.stdout[:120])
    for e in(".c",".o",".x"): os.remove(p+e) if not x.returncode or e!=".c" else None
print(tot,"functions,",sw,"bswap,",bad,"files with a wrong one")
