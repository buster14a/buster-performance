"""Classify the original instructions, weighted by their measured basic-block executions."""
import collections
import csv
import re
from pathlib import Path

root=Path(__file__).resolve().parent
rows=list(csv.DictReader((root/'instruction-counts.tsv').open(),delimiter='\t'))
for r in rows:
    r['count']=int(r['count'])
regs={}
for stem in ('a','b','c','d'):
    names=(f'r{stem}x',f'e{stem}x',f'{stem}x',f'{stem}l',f'{stem}h')
    regs.update((name,names[0]) for name in names)
for stem in ('si','di','bp','sp'):
    names=(f'r{stem}',f'e{stem}',stem,f'{stem}l')
    regs.update((name,names[0]) for name in names)
for i in range(8,16):
    regs.update((f'r{i}{suffix}',f'r{i}') for suffix in ('','d','w','b'))
fp={r['symbol'] for r in rows if r['assembly']=='mov rbp,rsp'}
vec=re.compile(r'^[xyz]mm\d+')
widths={'BYTE':1,'WORD':2,'DWORD':4,'QWORD':8,'XMMWORD':16,'YMMWORD':32,'ZMMWORD':64}
groups=collections.defaultdict(list)
for r in rows:groups[(r['symbol'],r['block'])].append(r)
for (symbol,block),items in groups.items():
    pointers={'rsp':('rsp',0)}
    if symbol in fp:pointers['rbp']=('rbp',0)
    def frame(s):
        m=re.search(r'\[(r[a-z0-9]+)([+-]0x[0-9a-f]+)?\]',s)
        if not m or m[1] not in pointers:return None
        origin,offset=pointers[m[1]]
        return origin,offset+(int(m[2],0) if m[2] else 0)
    stores=[]
    for r in items:
        op,*tail=r['assembly'].split(None,1)
        if op=='{evex}' and tail:op,*tail=tail[0].split(None,1)
        args=[a.strip() for a in tail[0].split(',')] if tail else []
        dst=args[0] if args else ''
        src=args[1] if len(args)>1 else ''
        store=frame(dst)
        load=frame(src)
        scalar_store=op in ('mov','movabs') and store and dst.split()[0] in widths
        vector_move=re.match(r'^v?mov(?:dq|ap|up)',op)
        record=None
        if scalar_store:
            width=widths[dst.split()[0]]
            immediate=re.fullmatch(r'(?:-?0x[0-9a-f]+|-?\d+)',src)
            r['class']='other immediate store to stack' if immediate else 'other scalar store to stack'
            record=(r,store,width)
            stores.append(record)
        elif vector_move and vec.match(dst) and load:
            r['class']='vector load from stack'
            size={'x':16,'y':32,'z':64}[dst[0]]
            # Attribute an uninterrupted run of scalar stores within these exact bytes. Requiring every
            # byte to be written distinguishes construction from reloading a vector that was spilled.
            matching=[]
            used=set()
            for prev,where,w in reversed(stores):
                pos=where[1]-load[1]
                if where[0]!=load[0] or pos<0 or pos+w>size:break
                matching.append(prev)
                used.update(range(pos,pos+w))
            if len(used)==size:
                for prev in matching:prev['class']='scalar stores building a vector on the stack'
                r['class']='vector load after scalar construction'
            stores=[]
        else:
            if op.startswith('kmov'):r['class']='mask transfer'
            elif op in ('push','pop','call','ret','leave'):r['class']='call, return or frame push/pop'
            elif op.startswith('j'):r['class']='branch'
            elif op=='lea':r['class']='address calculation'
            elif vector_move and store:r['class']='vector store to stack'
            elif vector_move:r['class']='other vector move'
            elif op.startswith(('v','k')):r['class']='vector or mask computation'
            elif store or load:r['class']='other stack access'
            elif op in ('mov','movabs') and dst in regs and src in regs:r['class']='general register move'
            elif op in ('mov','movabs') and dst in regs and re.fullmatch(r'(?:-?0x[0-9a-f]+|-?\d+)',src):r['class']='materialize scalar immediate'
            elif op.startswith('mov') and '[' in dst:r['class']='other scalar store'
            elif op.startswith('mov') and '[' in src:r['class']='other scalar load'
            else:r['class']='other integer or memory operation'
            # Allow register moves and address formation between element stores; a memory access
            # or transfer of control ends the proof for this reconstruction.
            if ((any('[' in a for a in args) and op!='lea') or op in ('call','push','pop','ret') or op.startswith('j')):stores=[]
        if op=='call':
            for reg in ('rax','rcx','rdx','rsi','rdi','r8','r9','r10','r11'):pointers.pop(reg,None)
        reg=regs.get(dst)
        if reg and not (op.startswith('j') or op in ('cmp','test','push','call')):
            value=frame(src) if op=='lea' else pointers.get(src) if op=='mov' else None
            pointers.pop(reg,None)
            if value and dst==reg:pointers[reg]=value
            if dst=='rsp':pointers['rsp']=('rsp',0)
counts=collections.Counter()
for r in rows:counts[r['class']]+=r['count']
print('category\tinstructions\tinstructions/byte\tpercent of lexer unit')
for key,value in counts.most_common():
    print(f'{key}\t{value}\t{value/41529578:.3f}\t{100*value/sum(counts.values()):.2f}')
print(f'TOTAL\t{sum(counts.values())}\t{sum(counts.values())/41529578:.3f}\t100.00')
