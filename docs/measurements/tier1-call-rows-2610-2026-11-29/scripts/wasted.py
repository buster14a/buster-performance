import re, collections, sys
d = sys.argv[1]
regs = {'rax':'rax eax ax al','rcx':'rcx ecx cx cl','rdx':'rdx edx dx dl','rsi':'rsi esi si sil','rdi':'rdi edi di dil',
        'r8':'r8 r8d r8w r8b','r9':'r9 r9d r9w r9b','r10':'r10 r10d r10w r10b','r11':'r11 r11d r11w r11b'}
alias={}
for k,v in regs.items():
    for a in v.split(): alias[a]=k
dis = {}; order = []
for line in open(f'{d}/speedtest1.dis'):
    m = re.match(r'\s*([0-9a-f]+):\t(.*)', line)
    if m:
        a=int(m.group(1),16); dis[a]=m.group(2).strip(); order.append(a)
nxt = {order[i]:order[i+1] for i in range(len(order)-1)}
kind = {}; cnt = {}; fn_of={}
for line in open(sys.argv[2]):
    f=line.rstrip('\n').split('\t'); a=int(f[2],16); kind[a]=f[3]; cnt[a]=int(f[5]); fn_of[a]=f[1]
def classify(p, r, depth, seen):
    # returns 'wasted', 'used' or 'unknown'
    steps = 0
    while p is not None and steps < 60:
        if p in seen: return 'unknown'
        seen = seen | {p}
        t = dis[p]; steps += 1
        kp = kind.get(p)
        if kp == 'R':
            p = nxt.get(p); continue
        if t.startswith('call'): return 'wasted'
        if t.startswith('ret'): return 'used' if r == 'rax' else 'wasted'
        ops = re.findall(r'%(\w+)', t)
        hits = [i for i,o in enumerate(ops) if alias.get(o)==r]
        if hits:
            mnem = t.split()[0]
            if kp == 'C': return 'wasted'
            if hits == [len(ops)-1] and re.match(r'(mov|movz|movs|lea|movabs|movslq|xor)', mnem) and '(' not in t.split(',')[-1]:
                if mnem.startswith('xor') and len(ops)==2: return 'wasted'
                if not mnem.startswith('xor'): return 'wasted'
            return 'used'
        m2 = re.match(r'jmp\s+([0-9a-f]+)', t)
        if m2: p = int(m2.group(1),16); continue
        if t.startswith('jmp'): return 'unknown'
        m3 = re.match(r'j\w+\s+([0-9a-f]+)', t)
        if m3:
            if depth > 6: return 'unknown'
            a1 = classify(int(m3.group(1),16), r, depth+1, seen); 
            if a1 != 'wasted': return a1
            p = nxt.get(p); depth += 1; continue
        p = nxt.get(p)
    return 'unknown'
res = collections.Counter(); perfn = collections.Counter(); total=0
for a,k in kind.items():
    if k != 'R' or cnt[a]==0: continue
    m = re.match(r'mov\s+0x[0-9a-f]+\(%rsp\),%(\w+)', dis[a])
    if not m: continue
    r = alias.get(m.group(1)); total += cnt[a]
    v = classify(nxt.get(a), r, 0, frozenset())
    res[v] += cnt[a]
    if v == 'wasted': perfn[fn_of[a]] += cnt[a]
print(f"R total {total:,}: " + ", ".join(f"{k} {v:,}" for k,v in res.items()))
for f,c in perfn.most_common(15): print(f"  {f:35s} {c:,}")
