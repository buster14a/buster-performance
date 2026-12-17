import sys, subprocess, re, collections
# Counts bytes saved if disp32->disp8/disp0, imm32->imm8 (0x81->0x83), mov r,0 -> xor, jcc/jmp rel32->rel8
def analyze(path):
    out = subprocess.run(["objdump","-d","--no-show-raw-insn" if False else "-d", path],capture_output=True,text=True).stdout
    tot=0; n=0; save=collections.Counter(); cnt=collections.Counter()
    insns=[]
    for line in out.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(.*)$', line)
        if not m: continue
        addr=int(m.group(1),16); bs=[int(x,16) for x in m.group(2).split()]; text=m.group(3)
        if not text:  # continuation line of long insn
            if insns: insns[-1][1].extend(bs)
            continue
        insns.append([addr,bs,text])
    for addr,bs,text in insns:
        n+=1; tot+=len(bs)
        i=0
        while i<len(bs) and bs[i] in (0x66,0xf2,0xf3): i+=1
        rex=0
        if i<len(bs) and 0x40<=bs[i]<=0x4f: rex=bs[i]; i+=1
        if i>=len(bs): continue
        op=bs[i]; two=False
        if op==0x0f: two=True; i+=1; op=bs[i] if i<len(bs) else 0
        i+=1
        mn=text.split()[0] if text else ''
        # branches
        if (not two and op==0xe9) or (two and 0x80<=op<=0x8f):
            k='jmp32' if not two else 'jcc32'
            cnt[k]+=1
            mt=re.search(r'\s([0-9a-f]+)\s<',text)
            if mt:
                disp=int(mt.group(1),16)-(addr+len(bs))
                if -128<=disp<=127:
                    cnt[k+'_fits8']+=1; save['rel8_'+k]+= (3 if k=='jmp32' else 4)
        has_modrm = two and op in (0xaf,0xb6,0xb7,0xbe,0xbf) or (not two and op in (0x01,0x03,0x09,0x0b,0x21,0x23,0x29,0x2b,0x31,0x33,0x39,0x3b,0x63,0x81,0x83,0x85,0x88,0x89,0x8b,0x8d,0xc7,0xc1,0xd3,0xf7,0xff,0x69))
        if not has_modrm or i>=len(bs): 
            continue
        modrm=bs[i]; mod=modrm>>6; rm=modrm&7; i+=1
        if mod!=3 and rm==4: i+=1  # SIB
        if mod==2 and not (mod==0 and rm==5):
            d=int.from_bytes(bytes(bs[i:i+4]),'little',signed=True); i+=4
            cnt['disp32']+=1
            base_rbp = (rm==5)
            if d==0 and not base_rbp: save['disp0']+=4; cnt['disp32_zero']+=1
            elif -128<=d<=127: save['disp8']+=3; cnt['disp32_fits8']+=1
        elif mod==1: i+=1
        elif mod==0 and rm==5: i+=4; cnt['rip']+=1
        if not two and op in (0x81,0x69) and i+4<=len(bs):
            imm=int.from_bytes(bytes(bs[i:i+4]),'little',signed=True)
            cnt['imm32_'+hex(op)]+=1
            if -128<=imm<=127: save['imm8_'+hex(op)]+=3; cnt['imm32_fits8_'+hex(op)]+=1
        if not two and op==0xc7 and mod==3 and i+4<=len(bs):
            imm=int.from_bytes(bytes(bs[i:i+4]),'little',signed=True)
            cnt['mov_ri32']+=1
            if imm==0: save['xor0']+= len(bs) - (3 if (rex&1) else 2); cnt['mov_ri32_zero']+=1
            elif imm>0: save['b8']+= len(bs)-(6 if (rex&1) else 5) if (rex&8)==0 or True else 0; cnt['mov_ri32_pos']+=1
    s=sum(save.values())
    print(f"{path}: insns={n} bytes={tot} avg={tot/max(n,1):.2f}  saved={s} ({100*s/max(tot,1):.1f}%)")
    print("  save:",dict(save))
    print("  cnt:",dict(cnt))
for p in sys.argv[1:]: analyze(p)
