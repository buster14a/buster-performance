#!/usr/bin/env python3
# semacells.py WF_SEMA INCLUDE MATRIX PLACES|new ARM...: each cell of a matrix's places through several compilers; an arm is NAME=COMMAND. Prints where an arm differs from the first.
import subprocess,sys,multiprocessing as mp,re,os,collections
S=os.environ['S']+'/sm/'; tool,inc,matrix,places=sys.argv[1:5]; arms=[a.split('=',1) for a in sys.argv[5:]]
src=open(inc+'/../../../tools/wavefront/wf_sema_cells.c').read()
ops=['sums','products','bits','shifts','shifted-right','floating-sums','floating-products','less','not-more','equal','declared-sums','declared-products','declared-comparisons','declared-integers']
new={'into':[o+k for k in('','-literal') for o in ops]+['first-arm','second-arm','floating-arms','integer'],'convert':['cast','floating-cast','integer']}[matrix]
P=new if places=='new' else places.split(',')
b=src[src.index(f'static const SemaRow sema_{matrix}_rows[]'):]; b=b[:b.index('\n};')]
R=re.findall(r'(?:BUSTER_SEMA_\w+\(|\{ )"((?:[^"\\]|\\.)*)"',b)
def run(j):
    r,p=j; w=mp.current_process()._identity[0]; u=subprocess.run([tool,'--unit',matrix,r,p],capture_output=True,text=True)
    if u.returncode or 'usage' in u.stderr: return r,p,[('no unit',u.stderr[:80])]
    f=f'{S}w{w}.c'; open(f,'w').write(u.stdout); out=[]
    for n,c in arms:
        q=subprocess.run(c.split()+['-w','-I'+inc,'-c',f,'-o',f+'.o'],capture_output=True,text=True)
        if q.returncode: out.append((n,'refused: '+re.sub(r'^.*compile failed \([^)]*\): ','',q.stderr.strip().split('\n')[0])[:150])); continue
        l=subprocess.run(['clang','-no-pie']+(['-fsanitize=undefined'] if 'sanitize' in c else [])+[f+'.o',S+'convert.o','-latomic','-o',f+'.x'],capture_output=True,text=True)
        if l.returncode: out.append((n,'link: '+l.stderr[:100])); continue
        x=subprocess.run([f+'.x'],capture_output=True,text=True,timeout=60); out.append((n,(f'ends {x.returncode} ' if x.returncode else '')+x.stdout.strip()+(' | '+x.stderr.strip().split('\n')[0][:170] if x.stderr else '')))
    return r,p,out
if __name__=='__main__':
    subprocess.run(['clang','-O1','-w','-I'+inc,'-c',inc+'/convert.c','-o',S+'convert.o'],check=True)
    with mp.Pool(4) as pool: res=pool.map(run,[(r,p) for r in R for p in P],chunksize=2)
    bad=0; g=collections.OrderedDict()
    for r,p,o in res:
        if o[0][0]=='no unit' or any(x[1]!=o[0][1] or x[1].startswith(('ends','refused','link')) for x in o):
            bad+=1
            for x in o[1:] if o[0][0]!='no unit' else o:
                if o[0][0]=='no unit' or x[1]!=o[0][1] or x[1].startswith(('ends','refused','link')): g.setdefault((x[0],p,x[1][:60] if x[1].startswith(('ends','refused','link')) else 'another answer'),[]).append((r,x[1],o[0][1]))
    print(len(res),'cells,',bad,'with a difference')
    # An arm called `none` is the driver without a planted fault: which cells of the others differ from it as well.
    names=[a[0] for a in arms]
    if 'none' in names:
        for a in names[names.index('none')+1:]:
            c=[(r,p) for r,p,o in res if o[0][0]!='no unit' and dict(o)[a]!=dict(o)['none']]; print(f'caught {a}: {len(c)} |',' '.join(f'{r}@{p}' for r,p in c[:4]))
    for (a,p,k),v in list(g.items())[:600]: print(f'{len(v):3} {a} {p}: {k} |',' '.join(x[0] for x in v[:5])[:90],'|',(v[0][1][:200] if k!='another answer' else ' '.join(y for y,z in zip(v[0][1].split(),v[0][2].split()) if y!=z)[:120]))
