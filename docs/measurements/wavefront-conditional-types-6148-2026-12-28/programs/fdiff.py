import subprocess,sys,re
def funcs(o):
    t=subprocess.run(['objdump','-dr','--no-show-raw-insn','--no-addresses',o],capture_output=True,text=True).stdout
    d={};cur=None
    for l in t.split('\n'):
        m=re.match(r'^(?:[0-9a-f]+ )?<(.+)>:$',l)
        if m: cur=m.group(1); d[cur]=[]
        elif cur and l.strip(): d[cur].append(re.sub(r'<[^>]*>','',re.sub(r'\b[0-9a-f]+ <','<',l)).strip())
    return d
a,b=funcs(sys.argv[1]),funcs(sys.argv[2])
import difflib
def norm(x): return [re.sub(r'^(j\w+|call)\s+.*',r'\1',l) for l in x if not l.startswith('int3')]
n=0
for f in b:
    if f not in a or norm(a[f])!=norm(b[f]):
        n+=1; print('##',f,len(a.get(f,[])),'->',len(b[f]))
        if len(sys.argv)>3:
            for l in list(difflib.unified_diff(norm(a.get(f,[])),norm(b[f]),lineterm='',n=2))[:int(sys.argv[3])]: print('   ',l)
print(len(a),len(b),'functions;',n,'differ')
