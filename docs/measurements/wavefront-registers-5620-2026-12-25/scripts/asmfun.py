# asmfun.py OBJ FUNC [EDIT]: one function of an object as assembly that gives the same bytes, with the edits that a variant asks for
# EDIT: entry=ASM (behind the frame's setup), exit=ASM (in front of the reload of rbx), HEX=ASM (in front of the instruction at that offset); several with ';'
import re,subprocess,sys
obj,fn=sys.argv[1],sys.argv[2]; edits=dict(x.split('=',1) for x in sys.argv[3:])
out=subprocess.run(['objdump','-dr',obj],capture_output=True,text=True).stdout.split('\n')
i=next(k for k,l in enumerate(out) if l.endswith('<%s>:'%fn)); ins=[]
for l in out[i+1:]:
    if not l.strip(): break
    m=re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*(?:\t(.*))?$',l)
    r=re.match(r'\s*([0-9a-f]+): (R_\S+)\s+(\S+)$',l)
    if r: ins[-1][3]=r.group(3); continue
    if m is None: raise SystemExit('? '+l)
    if m.group(3) is None: ins[-1][1]+=' '+m.group(2); continue
    ins.append([int(m.group(1),16),m.group(2),m.group(3),None])
while ins and ins[-1][2].strip()=='int3': ins.pop()
base=ins[0][0]; lab={a for a,_,t,_ in ins}; print('.text\n.p2align 4\n.globl %s\n.type %s,@function\n%s:'%(fn,fn,fn))
seen_sub=False
for a,b,t,r in ins:
    w=t.split(); j=re.match(r'(j\w+|call)\s+([0-9a-f]+)\s*<([^>]+)>',t)
    if t.startswith('mov    -0x8(%rbp),%rbx') and 'exit' in edits: 
        print('.L%x:'%a); print(edits['exit'].replace(';','\n')); print('.byte '+','.join('0x'+x for x in b.split())); continue
    print('.L%x:'%a)
    if '%x'%(a-base) in edits: print(edits['%x'%(a-base)].replace(';','\n'))
    if j and j.group(1)=='call': print('call %s'%(re.sub(r'-0x4$','',r) if r else j.group(3)))
    elif j: 
        assert int(j.group(2),16) in lab,t; print('%s .L%s'%(j.group(1),j.group(2)))
    elif r: raise SystemExit('relocation in '+t)
    else: print('.byte '+','.join('0x'+x for x in b.split()))
    if re.match(r'sub\s+\$0x[0-9a-f]+,%rsp',t) and not seen_sub:
        seen_sub=True
        if 'entry' in edits: print(edits['entry'].replace(';','\n'))
print('.size %s,.-%s\n.section .note.GNU-stack,"",@progbits'%(fn,fn))
