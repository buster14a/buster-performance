# regions.py DIS INSNS_M PREFIX FUNC [SRC]: executed instructions of one function by source region (nearest c_wavefront_lower.c line of the outermost frame), and by kind of instruction.
import re,sys,glob,collections,subprocess
binf,insn,pat,func=sys.argv[1],float(sys.argv[2]),sys.argv[3],sys.argv[4]
ops=collections.Counter()
for f in glob.glob(pat+'*.txt'):
    for l in open(f):
        a,o=l.split()[:2]; ops[int(a,16)]+=int(o)
so=insn/sum(ops.values())
dis=subprocess.run(['objdump','-d','--no-show-raw-insn','--disassemble='+func,binf],capture_output=True,text=True).stdout
ins=[]
for l in dis.split('\n'):
    m=re.match(r'^\s*([0-9a-f]+):\s+(.*)$',l)
    if m: ins.append((int(m.group(1),16),' '.join(m.group(2).split())))
al=subprocess.run(['addr2line','-i','-e',binf]+['0x%x'%a for a,_ in ins],capture_output=True,text=True)
out=subprocess.run(['addr2line','-i','-a','-e',binf],input='\n'.join('0x%x'%a for a,_ in ins),capture_output=True,text=True).stdout
line={}; cur=None
for l in out.split('\n'):
    if l.startswith('0x'): cur=int(l,16); line[cur]=0
    elif cur is not None and 'c_wavefront_lower.c' in l:
        m=re.search(r':(\d+)',l)
        if m: line[cur]=int(m.group(1))
marks=[int(x) for x in sys.argv[5].split(',')]; names=sys.argv[6].split(',')
R=collections.Counter(); K=collections.Counter(); T=0; stat=collections.Counter()
for a,t in ins:
    n=ops.get(a,0)*so; T+=n; ln=line.get(a,0); r='?'
    for m,nm in zip(marks,names):
        if ln>=m: r=nm
    R[r]+=n; stat[r]+=1
    op=t.split()[0]; g='other'
    if op in('push','pop'): g='push/pop'
    elif re.search(r'\(%rsp\)',t): g='stack load' if re.search(r'\(%rsp\),',t) and op.startswith('mov') else 'stack store' if op.startswith('mov') else 'stack operand'
    elif 'eng' in t or re.search(r'\(%rip\)',t): g='engine/static' if op!='lea' else 'lea rip'
    elif op[0]=='j': g='branch'
    elif op=='call': g='call'
    elif op.startswith('mov') and '(' in t: g='memory mov'
    elif op.startswith('cmov') or op.startswith('set'): g='cmov/set'
    elif op in('mov','movl','movzbl','movzwl') : g='reg mov'
    elif op in ('cmp','test','cmpl','cmpb','testb'): g='cmp/test'
    K[g]+=n
print('%s: %.2f M executed, %d static'%(func,T,len(ins)))
print('  regions: '+', '.join('%s %.2f M (%d)'%(k,v,stat[k]) for k,v in sorted(R.items(),key=lambda x:-x[1])))
print('  kinds:   '+', '.join('%s %.2f'%(k,v) for k,v in K.most_common()))
