# Each commit that has changed lane.c, moved before and after: the move has to keep the changed lines. replay.py REPO TOOL NAMES
import subprocess,sys,re,os,tempfile,collections,difflib
R,TOOL,NAMES=sys.argv[1:]
def git(*a,d=R): return subprocess.run(['git','-C',d,*a],capture_output=True,check=True).stdout
log=git('log','--follow','--no-merges','--format=%H','--name-only','origin/main','--','src/buster/lane.c').decode().split('\n')
com=[]; h=None
for l in log:
    if re.fullmatch('[0-9a-f]{40}',l): h=l
    elif l: com.append((h,l))
# the list, for this file alone
t=open(NAMES).read(); sec=t[t.index('file src/buster/lane.c'):t.index('new src/buster/string.h')]; tops=[x for x in re.split(r'(?m)^(?=new )',t[t.index('new src/buster/string.h'):]) if re.match(r'new src/buster/(arena|lane|exit_helper)',x)]
W=tempfile.mkdtemp(); git('init','-q',d=W); os.makedirs(W+'/src/buster/tools/ci')
open(W+'/src/buster/tools/ci/restructure.names','w').write(sec+''.join(tops)); open(W+'/src/buster/tools/ci/restructure.map','w').write('# none\n')
git('add','-A',d=W); git('-c','user.name=a','-c','user.email=a@a','commit','-qm','a',d=W)
def move(b):
    open(W+'/src/buster/lane.c','wb').write(b); git('add','-A',d=W)
    r=subprocess.run([TOOL,'apply',W],capture_output=True)
    out={}
    if r.returncode==0:
        for f in sorted(os.listdir(W+'/src/buster')):
            if f.endswith(('.c','.h')): out[f]=open(W+'/src/buster/'+f,'rb').read()
    git('reset','-q','--hard',d=W); git('clean','-fdq',d=W); return r,out
def changed(a,b):
    c=collections.Counter()
    x=a.decode().split('\n'); y=b.decode().split('\n')
    for l in difflib.unified_diff(x,y,lineterm='',n=0):
        if l[:3] in('+++','---') or l[:2]=='@@': continue
        s=re.sub(r'\b(static|BUSTER_MAYBE_UNUSED)\s+','',l[1:]).strip()
        if s: c[l[0]+s]+=1
    return c
def dropped(r):
    c=collections.Counter()
    for l in r.stdout.decode().split('\n'):
        m=re.match(r'dropped: [^:]*:\d+: (.*)',l)
        if m: c[re.sub(r'\b(static|BUSTER_MAYBE_UNUSED)\s+','',m.group(1)).strip()]+=1
    return c
bare=lambda s: re.sub(r'^extern ','',re.sub(r'__attribute__\(\([^()]*(\([^()]*\))?[^()]*\)\)\s*','',s)).rstrip(';')
same=stops=refused=seen=0; other=[]; lines=0
for h,p in com:
    try: a=git('show',h+'^:'+p)
    except subprocess.CalledProcessError: continue
    seen+=1; b=git('show',h+':'+p); ra,oa=move(a); rb,ob=move(b)
    if not oa or not ob: refused+=1; other.append((h[:9],'refused',(ra.stderr+rb.stderr).decode()[:300])); continue
    o=changed(a,b); n=collections.Counter()
    for f in set(oa)|set(ob): n+=changed(oa.get(f,b''),ob.get(f,b''))
    da,db=dropped(ra),dropped(rb); d=collections.Counter({'-'+k:v for k,v in (da-db).items()})+collections.Counter({'+'+k:v for k,v in (db-da).items()})
    lost=o-n; new=n-o; lines+=sum(o.values()); stops+=bool(d)
    # what has no place after the move, and there merge stops
    lost-=d
    # a condition that stands in two files, and the declaration that a header gets
    heads={k[0]+bare(k[1:]) for k in o}
    new=collections.Counter({k:v for k,v in new.items() if not(k in o or k[0]+bare(k[1:]) in heads)})
    # the same lines, which diff has matched otherwise
    for c in(lost,new):
        for k in list(c):
            t2=('-' if k[0]=='+' else '+')+k[1:]
            m=min(c[k],c.get(t2,0)); c[k]-=m; c[t2]-=m
    lost+=collections.Counter(); new+=collections.Counter()
    if not lost and not new: same+=1
    else: other.append((h[:9],'lost',list(lost.items())[:6],'new',list(new.items())[:6]))
print(seen,'commits with',lines,'changed lines:',same,'keep all of them,',refused,'refused. In',stops,'of them something has no place after the move, so that merge stops')
for x in other: print(' ',*x)
