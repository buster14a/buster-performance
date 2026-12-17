import sys,re
diff=open(sys.argv[1]).read().split('\n')
head=open(sys.argv[2]).read()
sel=set(int(x) for x in sys.argv[4].split(',')) if sys.argv[4] else set()
hunks=[];cur=None
for ln in diff:
    if ln.startswith('@@'):
        cur={'old':[],'new':[]}; hunks.append(cur); continue
    if cur is None or ln.startswith('---') or ln.startswith('+++'): continue
    if ln.startswith('+'): cur['new'].append(ln[1:])
    elif ln.startswith('-'): cur['old'].append(ln[1:])
    elif ln.startswith(' ') or ln=='':
        cur['old'].append(ln[1:] if ln else ''); cur['new'].append(ln[1:] if ln else '')
    elif ln.startswith('\\'): pass
for i,h in enumerate(hunks,1):
    if i in sel:
        new='\n'.join(h['new']); old='\n'.join(h['old'])
        assert head.count(new)==1,(i,head.count(new))
        head=head.replace(new,old)
open(sys.argv[3],'w').write(head)
