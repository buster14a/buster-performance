import re, glob, statistics as st, collections
def table(prefix, parse, variants):
    data=collections.defaultdict(lambda: collections.defaultdict(list))
    for f in glob.glob(f'out/{prefix}-*.txt'):
        m=re.match(rf'out/{prefix}-(.*)-(\d+)\.txt',f); v=m.group(1)
        for k,x in parse(open(f).read()): data[k][v].append(x)
    for k in data:
        base=data[k]['main']
        if not base: continue
        bm=st.median(base); row=[]
        for v in variants:
            xs=data[k].get(v,[])
            if not xs: continue
            sep = '>' if min(xs)>max(base) else '<' if max(xs)<min(base) else ' '
            row.append(f'{v}:{st.median(xs)/bm:.3f}{sep}')
        print(f'{k[:34]:34s} main={bm:.4g} n={len(base)}  '+' '.join(row))
def dis(t):
    for m in re.finditer(r'^(\S+(?: \S+)?)\s+ns/(insn|byte)=([\d.]+).*cycles=([\d.]+) instructions=([\d.]+)',t,re.M):
        yield m.group(1)+' ns',float(m.group(3)); yield m.group(1)+' cyc',float(m.group(4)); yield m.group(1)+' ins',float(m.group(5))
    m=re.search(r'decoder\+format=([\d.]+)ms',t); yield 'init decoder ms',float(m.group(1))
def asm(t):
    m=re.search(r'init: ([\d.]+) ms',t); yield 'init',float(m.group(1))
    l=t.strip().split('\n')[-1].split()
    for n,x in zip('lex parse match layout encode object total'.split(),l): yield n,float(x)
print('== x86-disassembler'); table('dis',dis,['pr','fix','main-dis16','main-dis32','main-dis48','main-dis64','pr-dis16','pr-dis32','pr-dis48','pr-dis64'])
print('== assembler'); table('asm',asm,['pr','fix'])
def fs(t):
    for m in re.finditer(r'^foreign-strings (\S+) count (\d+) units (\d+) (.*?) runs \d+: (.*?) wall',t,re.M):
        name=f'{m.group(1)} {m.group(4) or "-"}'
        for k,x in re.findall(r'(\w+) ([\d.]+) us',m.group(5)): yield f'{name} {k}',float(x)
import sys
if len(sys.argv)>1:
    import os; os.rename('out','out1') if os.path.isdir('out') and not os.path.isdir('out1') else None
