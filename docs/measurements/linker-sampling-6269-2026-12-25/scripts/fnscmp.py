# which functions that the linker's comparison can reach differ between two revisions
import subprocess,re,sys
A,B=sys.argv[1:3]; F=['wf_bench.c','wf_bench_linker.c','wf_bench_sweep.c','wf_bench_corpora.c','wf_bench_builds.c']
def fns(rev):
    r={}
    for f in F+['wf_scratch.h','wf_hot_functions.h']:
        p=subprocess.run(['git','show','%s:tools/wavefront/%s'%(rev,f)],capture_output=True,text=True)
        lines=p.stdout.split('\n'); i=0
        while i<len(lines):
            m=re.match(r'^(?:static |int |__attribute__).*?\b([a-z_0-9]+)\(.*[^;]$',lines[i])
            if m and i+1<len(lines) and lines[i+1]=='{':
                j=i+1
                while lines[j]!='}': j+=1
                r[m[1]]='\n'.join(lines[i:j+1]); i=j
            i+=1
    return r
a,b=fns(A),fns(B)
def reach(r,roots):
    seen=set(); todo=list(roots)
    while todo:
        n=todo.pop()
        if n in seen or n not in r or n=='main': continue
        seen.add(n); todo+=[w for w in set(re.findall(r'\b[a-z_][a-z_0-9]+(?=\()',re.sub(r'"(?:[^"\\\\]|\\\\.)*"','""',r[n].split('\n',1)[1])))|set(re.findall(r'[=(,?:] *&?((?:wf|linker)[a-z_0-9]+)(?=[,;) ])',r[n].split('\n',1)[1])) if w in r and w!=n]
    return seen
roots=[n for n in a if (n.startswith('linker_') or n.startswith('wfb_linker')) and 'test' not in n]
s=reach(a,roots)|reach(b,roots)
print(len(a),len(b),'functions;',len(roots),'roots;',len(s),'reached')
print('changed, reached:',sorted(n for n in s if a.get(n)!=b.get(n)))
print('changed, not reached:',sorted(n for n in set(a)|set(b) if n not in s and a.get(n)!=b.get(n)))
