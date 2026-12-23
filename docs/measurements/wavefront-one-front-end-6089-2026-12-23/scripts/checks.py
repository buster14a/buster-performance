#!/usr/bin/env python3
# checks.py OUT NAME=DRIVER[,ARG...]...: every unit through clang and each driver: exit/object/message
import sys,subprocess,os,tempfile,concurrent.futures as cf,re
S=__import__('os').environ['WORK']
units=[]
import glob
for tag,path in (('bad',__import__('os').environ['BUSTER']+'/tests/wavefront/diag/tokens-bad.txt'),('body',S+'/checks/constraints.txt'),('extra',S+'/checks/extra.txt')):
    for l in open(path,encoding='utf-8'):
        l=l.rstrip('\n')
        if l and not l.startswith('#') and '|' in l:
            n,u=l.split('|',1); units.append((tag+'-'+n,u.replace('\\n','\n')))
for l in open(S+'/checks/required.txt',encoding='utf-8'):
    n,m,u=l.rstrip('\n').split('|',2); units.append((n,u.replace('\\\\','\x01').replace('\\n','\n').replace('\x01','\\')))
for f in sorted(glob.glob(S+'/review/wf-6089/probes/*.c')): units.append(('probe-'+f.split('/')[-1][:-2],open(f).read()))
if len({n for n,_ in units})!=len(units): raise SystemExit('names repeat')
only=__import__('os').environ.get('ONLY')
if only: units=[u for u in units if re.search(only,u[0])]
drv=[(a.split('=',1)[0],a.split('=',1)[1].split(',')) for a in sys.argv[2:]]
def msg(e):
    e=e.decode('utf-8','replace').strip().split('\n')[0]
    m=re.match(r'^.*?compile failed \([^)]*\): (.*)$',e); return (m.group(1) if m else e)
def one(u):
    name,src=u; row=[name]
    with tempfile.TemporaryDirectory(dir=S) as d:
        c=os.path.join(d,'t.c'); open(c,'w').write(src+'\n')
        r=subprocess.run(['clang','-std=c17','-w','-fsyntax-only',c],capture_output=True); row.append(str(r.returncode))
        for n,cmd in drv:
            o=os.path.join(d,'t.o')
            if os.path.exists(o): os.unlink(o)
            try: r=subprocess.run(cmd+['-c',c,'-o',o],capture_output=True,timeout=3)
            except subprocess.TimeoutExpired: row.append('124/no/runs forever'); continue
            row.append(f"{128-r.returncode if r.returncode<0 else r.returncode}/{'yes' if os.path.exists(o) else 'no'}/{msg(r.stderr)}")
    return row
with cf.ThreadPoolExecutor(4) as ex: rows=list(ex.map(one,units))
with open(sys.argv[1],'w') as f:
    f.write('\t'.join(['unit','clang']+[n for n,_ in drv])+'\n')
    for r in rows: f.write('\t'.join(r)+'\n')
print(len(rows),'units')
