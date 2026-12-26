# hotslots.py DIR...: loads and stores of rbp slots in sqlite3VdbeExec by how often they run, from callgrind's counts by address
import re,subprocess,sys,collections
FN='sqlite3VdbeExec'
def counts(d):
    C=collections.Counter(); cur=None; on=False; skip=0
    for l in open(d+'/cg.st.1'):
        l=l.rstrip('\n')
        if l.startswith('fn='): on=FN in l; continue
        if l.startswith('calls='): skip=1; continue
        if skip: skip=0; continue
        if on and l.startswith('0x'):
            p=l.split(); C[int(p[0],16)]+=int(p[2]) if len(p)>2 else 0
    return C
for d in sys.argv[1:]:
    C=counts(d); sym=[x.split() for x in subprocess.run(['nm','-S',d+'/st'],capture_output=True,text=True).stdout.split('\n') if x.endswith(' '+FN)][0]; lo=int(sym[0],16); hi=lo+int(sym[1],16)
    dis=subprocess.run(['objdump','-d','--no-show-raw-insn','--start-address=%d'%lo,'--stop-address=%d'%hi,d+'/st'],capture_output=True,text=True).stdout
    L=collections.Counter(); W=collections.Counter(); kinds=collections.Counter(); n=0; tot=0
    for l in dis.split('\n'):
        m=re.match(r'\s*([0-9a-f]+):\s+(\S+)\s*(.*)$',l)
        if not m: continue
        a=int(m.group(1),16); op=m.group(2); arg=m.group(3).split('#')[0].strip(); c=C.get(a,0); tot+=c; kinds[re.sub(r'[bwlq]$','',op) if op.startswith('mov') else op]+=c
        s=re.search(r'(-0x[0-9a-f]+)\(%rbp\)',arg)
        if s and not op.startswith('lea'):
            store=op.startswith('mov') and arg.rstrip().endswith('(%rbp)'); (W if store else L)[s.group(1)]+=c
    print('==',d.split('/')[-1],'%.1f M instructions; slot loads %.1f M, slot stores %.1f M'%(tot/1e6,sum(L.values())/1e6,sum(W.values())/1e6)); 
    print('  most loaded:',', '.join('%s %.1f'%(k,v/1e6) for k,v in L.most_common(9))); print('  most stored:',', '.join('%s %.1f'%(k,v/1e6) for k,v in W.most_common(6)))
    print('  kinds:',', '.join('%s %.0f'%(k,v/1e6) for k,v in kinds.most_common(12)))
