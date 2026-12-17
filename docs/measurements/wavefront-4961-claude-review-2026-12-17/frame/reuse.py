# Model of statement-scoped reuse of temporary frame slots, from an object's disassembly.
# Frame slots are allocated downward in source order (c_wavefront_lower.c), so a function's
# distinct rbp offsets, sorted from rbp down, are its allocation order, and the gap to the next
# offset above is a slot's size (unaccessed padding included). A slot counts as a temporary when
# it is accessed at most twice, never by lea, within W instructions; the model releases it LIFO
# (a statement watermark) once its last access is passed, and never releases anything else.
# It reports where today's operands would sit and how many would then fit disp8.
import sys,re,subprocess,collections
W=int(sys.argv[1]); paths=sys.argv[2:]
for path in paths:
    out=subprocess.run(["objdump","-d",path],capture_output=True,text=True).stdout
    fns=collections.defaultdict(list); fn=None; idx=0
    for line in out.splitlines():
        m=re.match(r'^[0-9a-f]+ <(.*)>:$',line)
        if m: fn=m.group(1); idx=0; continue
        m=re.match(r'^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2} )+\s*(\S.*)$',line)
        if not m: continue
        idx+=1; t=m.group(1)
        for s,d in re.findall(r'(-?)0x([0-9a-f]+)\(%rbp\)',t):
            v=int(d,16)*(-1 if s else 1)
            fns[fn].append((v,idx,t.startswith('lea')))
    tot=fit0=fit1=0; frame0=frame1=0; ntemp=0; nslot=0; tempops=0
    for f,acc in fns.items():
        slots=collections.defaultdict(list)
        for v,i,lea in acc: slots[v].append((i,lea))
        tot+=len(acc)
        fit0+=sum(1 for v,i,l in acc if -128<=v<=127)
        neg=sorted((o for o in slots if o< -40),reverse=True)
        if not neg:
            fit1+=sum(1 for v,i,l in acc if -128<=v<=127); continue
        size={}; prev=-40
        for o in neg: size[o]=prev-o; prev=o
        frame0+=-neg[-1]
        info={}
        for o in neg:
            a=slots[o]; first=min(i for i,l in a); last=max(i for i,l in a)
            temp=len(a)<=2 and not any(l for i,l in a) and last-first<=W
            info[o]=(first,last,temp); nslot+=1; ntemp+=temp; tempops+=len(a) if temp else 0
        cur=-40; stack=[]; new={}; deepest=-40
        for o in neg:  # allocation order
            first,last,temp=info[o]
            while stack and info[stack[-1][0]][2] and info[stack[-1][0]][1]<first:
                q,qcur=stack.pop(); cur=qcur
            stack.append((o,cur)); cur-=size[o]; new[o]=cur; deepest=min(deepest,cur)
        frame1+=-deepest
        for v,i,l in acc:
            nv=new.get(v,v)
            if -128<=nv<=127: fit1+=1
    print(f"{path} W={W}: rbp operands {tot}; slots {nslot}, temporaries {ntemp} ({tempops} operands); "
          f"disp8 today {fit0} ({100*fit0/tot:.0f}%), with reuse {fit1} ({100*fit1/tot:.0f}%), +{3*(fit1-fit0)} bytes; "
          f"summed frame depth {frame0} -> {frame1} bytes")
