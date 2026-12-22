#!/usr/bin/env python3
# patterns.py [ARM]: how many executed instructions of the arm fall into the patterns of the small fixes (callgrind counts, by address)
import re,sys
sys.argv=[sys.argv[0]]+(sys.argv[1:] or ['opt']); src=open(__file__.rsplit('/',1)[0]+'/account.py').read()
exec(src[:src.index("R=[]")])
rows=[]
for name,f,bin_ in P:
    cnt=load(f'{S}/cg/{X}.{f}.out'); I=dis(f'{S}/exe/{X}.{bin_}'); pos={a:i for i,(a,_,_) in enumerate(I)}; r=dict(total=sum(cnt.values()))
    # B: runs of 8 or more moves between vector registers and the frame
    v=lambda k: I[k][1].startswith('mov') and 'xmm' in I[k][2] and '[rbp' in I[k][2]
    i=0; b=0
    while i<len(I):
        if v(i):
            j=i
            while j<len(I) and v(j): j+=1
            if j-i>=8: b+=sum(cnt.get(I[k][0],0) for k in range(i,j))
            i=j
        else: i+=1
    r['B: vector stack moves in runs of 8+']=b
    # D: backward jumps to a block of at most 8 instructions that ends in a conditional branch and calls nothing
    d=alld=0
    for a,op,ar in I:
        n=cnt.get(a,0)
        if op=='jmp' and n and re.match(r'^(0x)?[0-9a-f]+$',ar):
            t=int(ar,16)
            if t<a and t in pos:
                alld+=n; k=pos[t]; m=0
                while m<=9 and k+m<len(I) and I[k+m][1][0]!='j' and I[k+m][1] not in('call','ret','leave'): m+=1
                if m<=8 and k+m<len(I) and I[k+m][1][0]=='j' and I[k+m][1]!='jmp': d+=n
    r['D: backward jumps']=alld; r['D: of them, to a short test']=d
    # E: a condition made into a register and tested again
    e=c=cj=0; T={int(ar,16) for _,op,ar in I if op[0]=='j' and re.match(r'^(0x)?[0-9a-f]+$',ar)}
    for i,(a,op,ar) in enumerate(I):
        n=cnt.get(a,0)
        if not n: continue
        if op.startswith('set'):
            j=i+1; extra=1
            while j<len(I) and j<i+7 and (I[j][1] in('movzx','xor','mov','test') or I[j][1] in('je','jne','jp','jnp') and I[j][1]!=I[i][1]):
                if I[j][1]=='test':
                    if j+1<len(I) and I[j+1][1] in('je','jne'): e+=sum(min(n,cnt.get(I[k][0],0)) for k in range(i,j+1))
                    break
                j+=1
        if op=='mov' and re.match(r'e\w+,0x[01]$',ar) and i+2<len(I) and I[i+1][1]=='test' and I[i+2][1] in('je','jne'):
            if I[i+1][0] in T: cj+=2*n
            else: c+=2*n
    r['E: set, widen, test before a jump']=e; r['E: a constant that is tested']=c; r['a constant tested where paths join']=cj
    rows.append((name,r))
keys=list(rows[0][1]); print('%-40s'%f'M executed instructions, {X}',*('%11s'%n for n,_ in rows))
for k in keys: print('%-40s'%k,*('%11.1f'%(r[k]/1e6) for _,r in rows))
