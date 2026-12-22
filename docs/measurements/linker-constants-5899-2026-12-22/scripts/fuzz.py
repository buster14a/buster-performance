# fuzz.py LD INPUT OPTIONS SEED SECONDS: random edits of a few of a large link's objects through buster-ld's daemon, each
# output compared with a fresh link's bytes. Edits keep the objects' sizes. For the record of buster#5900 alone.
import os,random,struct,subprocess,sys,time,shutil,collections
ld,inp,options,seed,seconds=sys.argv[1],sys.argv[2],sys.argv[3].split(','),int(sys.argv[4]),float(sys.argv[5])
options=[o for o in options if o]; R=random.Random(seed)
line=open('/home/user/buster/build/5898/line-'+inp).read().split()
D='/dev/shm/fuzz-%s-%d'%(inp,os.getpid()); os.makedirs(D)
objects=[i for i,a in enumerate(line) if a.endswith('.o') and ('5846' in a or 'inputs' in a or 'self' in a) and 'crt' not in os.path.basename(a)]
picked=R.sample(objects,min(5,len(objects)))+[objects[0]]
picked=list(dict.fromkeys(picked))
class Obj:
    def __init__(s,path):
        s.orig=bytearray(open(path,'rb').read()); s.b=bytearray(s.orig)
        h=struct.unpack_from('<16sHHIQQQIHHHHHH',s.b,0); s.shoff,n,x=h[6],h[12],h[13]
        s.sh=[struct.unpack_from('<IIQQQQIIQQ',s.b,s.shoff+64*i) for i in range(n)]
        st=s.sh[x][4]; s.names=[bytes(s.b[st+k[0]:s.b.index(0,st+k[0])]).decode() for k in s.sh]
        s.strings=[i for i,k in enumerate(s.sh) if k[1]==1 and k[2]&0x32==0x32 and k[9]==1 and k[5]]
        s.constants=[i for i,k in enumerate(s.sh) if k[1]==1 and k[2]&0x12==0x12 and k[9]>1 and k[5]]
        s.eh=[i for i,k in enumerate(s.sh) if s.names[i]=='.eh_frame' and k[5]]
        s.text=[i for i,k in enumerate(s.sh) if k[1]==1 and k[2]&4 and k[5]>16]
        s.info=[i for i,k in enumerate(s.sh) if s.names[i] in('.debug_info','.debug_line','.debug_loclists') and k[5]]
        s.rela={k[7]:i for i,k in enumerate(s.sh) if k[1]==4}
        s.symtab=[i for i,k in enumerate(s.sh) if k[1]==2][0]
    def span(s,i): return s.sh[i][4],s.sh[i][5]
    def sym(s,n): return struct.unpack_from('<IBBHQQ',s.b,s.sh[s.symtab][4]+24*n)
    def starts(s,i):
        o,z=s.span(i); r=[0]; r+=[k+1 for k in range(z-1) if s.b[o+k]==0]; return r
    def text_of(s,i,at):
        o,z=s.span(i); return bytes(s.b[o+at:s.b.index(0,o+at)])
def m_letter(o):
    if not o.strings: return None
    i=R.choice(o.strings); at=R.choice(o.starts(i)); t=o.text_of(i,at)
    if not t: return None
    for _ in range(R.choice((1,1,1,3))): o.b[o.span(i)[0]+at+R.randrange(len(t))]=R.choice(b'abcdefghijklmnopqrstuvwxyz')
    return 'letter'
def m_same(o):
    if not o.strings: return None
    i=R.choice(o.strings); by=collections.defaultdict(list)
    for at in o.starts(i): by[len(o.text_of(i,at))].append(at)
    c=[v for k,v in by.items() if k and len(v)>1]
    if not c: return None
    a,b=R.sample(R.choice(c),2); t=o.text_of(i,b); f=o.span(i)[0]; o.b[f+a:f+a+len(t)]=t
    return 'same'
def m_constant(o):
    if not o.constants: return None
    i=R.choice(o.constants); f,z=o.span(i); e=o.sh[i][9]; a=R.randrange(z//e)*e
    if R.random()<.3: b=R.randrange(z//e)*e; o.b[f+a:f+a+e]=o.b[f+b:f+b+e]
    else: o.b[f+a+R.randrange(e)]=R.randrange(256)
    return 'constant'
def m_constref(o):
    c=[]
    for i,k in enumerate(o.sh):
        if k[1]!=1 or not k[2]&2: continue
        for f,off,info,add in relocs(o,i):
            s=o.sym(info>>32)
            if s[3] in o.constants and s[1]&15!=3: c.append((f,info,s))
    if not c: return None
    f,info,s=R.choice(c); n=o.sh[o.symtab][5]//24; same=[j for j in range(1,n) if o.sym(j)[3]==s[3] and o.sym(j)[1]&15!=3]
    struct.pack_into('<Q',o.b,f+8,(R.choice(same)<<32)|(info&0xffffffff)); return 'constref'
def m_nul(o):
    if not o.strings: return None
    i=R.choice(o.strings); f,z=o.span(i); c=[k for k in range(1,z-1) if o.b[f+k]==0 and o.b[f+k+1]!=0]
    if not c: return None
    k=R.choice(c); o.b[f+k],o.b[f+k+1]=o.b[f+k+1],0; return 'nul'
def records(o,i):
    f,z=o.span(i); at=0; r=[]
    while at+8<=z:
        n,c=struct.unpack_from('<II',o.b,f+at)
        if n==0: break
        r.append((at,n+4,c)); at+=n+4
    return r
def m_fde(o):
    if not o.eh: return None
    i=R.choice(o.eh); r=[x for x in records(o,i) if x[2] and x[1]>20]
    if not r: return None
    at,n,_=R.choice(r); o.b[o.span(i)[0]+at+R.randrange(18,n)]=R.randrange(256); return 'fde'
def m_cie(o):
    if not o.eh: return None
    i=R.choice(o.eh); r=[x for x in records(o,i) if not x[2]]
    at,n,_=R.choice(r); o.b[o.span(i)[0]+at+n-1]^=1; return 'cie'
def relocs(o,i):
    k=o.rela.get(i)
    if k is None: return []
    f,z=o.span(k); return [(f+j,)+struct.unpack_from('<QQq',o.b,f+j) for j in range(0,z,24)]
def m_ref(o):
    c=[]
    for i,k in enumerate(o.sh):
        if k[1]!=1: continue
        for f,off,info,add in relocs(o,i):
            s=o.sym(info>>32)
            if s[3] in o.strings: c.append((i,f,info,add,s))
    if not c: return None
    c=R.sample(c,min(len(c),1)); i,f,info,add,s=c[0]
    if s[1]&15==3: struct.pack_into('<q',o.b,f+16,R.choice(o.starts(s[3])))
    else:
        n=o.sh[o.symtab][5]//24; same=[j for j in range(1,n) if o.sym(j)[3]==s[3] and o.sym(j)[1]&15!=3]
        struct.pack_into('<Q',o.b,f+8,(R.choice(same)<<32)|(info&0xffffffff))
    return 'ref'+('-debug' if o.names[i].startswith('.debug') else '')
def m_bytes(o,sections,name):
    if not sections: return None
    i=R.choice(sections); f,z=o.span(i); taken=set()
    for _,off,_,_ in relocs(o,i): taken.update(range(off-4,off+8))
    for _ in range(20):
        k=R.randrange(z)
        if k not in taken: o.b[f+k]=R.randrange(256); return name
    return None
def m_text(o): return m_bytes(o,o.text,'text')
def m_info(o): return m_bytes(o,o.info,'debug')
def m_moved(o):
    if not o.eh: return None
    r=relocs(o,o.eh[0])
    if len(r)<2: return None
    a=R.randrange(len(r)-1); x,y=r[a],r[a+1]
    if x[2]!=y[2]: return None
    d=min(16,abs(y[3]-x[3])//2)&~3; struct.pack_into('<q',o.b,y[0]+16,y[3]+R.choice((-d,d))); return 'moved'
def m_size(o):
    n=o.sh[o.symtab][5]//24; c=[j for j in range(1,n) if o.sym(j)[1]&15 in(1,2) and o.sym(j)[3] not in(0,0xfff1,0xfff2)]
    if not c: return None
    j=R.choice(c); struct.pack_into('<Q',o.b,o.sh[o.symtab][4]+24*j+16,max(0,o.sym(j)[5]-R.choice((1,4)))); return 'size'
def m_back(o): o.b[:]=o.orig; return 'back'
moves=[m_constant]*3+[m_constref]*4+[m_letter]*5+[m_same,m_nul]+[m_fde]*4+[m_cie]+[m_ref]*4+[m_text]*2+[m_info,m_moved,m_moved,m_size,m_back]
objs=[]
for i in picked:
    o=Obj(line[i]); p='%s/%d.o'%(D,i); open(p,'wb').write(o.b); objs.append((o,p)); line[i]=p
env=dict(os.environ,BUSTER_LD_SOCKET=D+'/s'); fresh_env={k:v for k,v in os.environ.items() if k!='BUSTER_LD_SOCKET'}
daemon=subprocess.Popen([ld,'--daemon','--socket',D+'/s'],stdout=subprocess.DEVNULL,stderr=open(D+'/daemon.log','w'))
while not os.path.exists(D+'/s'): time.sleep(.01)
def link(out,e): 
    q=subprocess.run([ld,'--time']+options+line+['-o',D+'/'+out],env=e,capture_output=True); return q.returncode,b'write' in q.stdout+q.stderr
stats=collections.Counter(); bad=0
rc,full=link('out',env); assert rc==0 and full
end=time.time()+seconds; n=0
while time.time()<end and bad<5:
    todo=R.sample(objs,R.choice((1,1,1,2))); names=[]
    for o,p in todo:
        for _ in range(R.choice((1,1,1,1,2,4))):
            m=R.choice(moves)(o)
            if m: names.append(m)
        open(p,'wb').write(o.b)
    a,full=link('out',env); b,_=link('fresh',fresh_env); n+=1
    same=a==b and (a!=0 or subprocess.run(['cmp','-s',D+'/out',D+'/fresh']).returncode==0)
    kind='+'.join(sorted(set(names))) or 'none'
    for k in set(names): stats[k,'full' if full else 'patched']+=1
    stats['all','full' if full else 'patched']+=1
    if b!=0:
        stats['refused','']+=1
        for o,p in todo: m_back(o); open(p,'wb').write(o.b)
    # A string's end that moved without its symbol keeps its section whole from then on: undone after the next link.
    for o,p in todo:
        if 'nul' in names: m_back(o)
    if not same:
        bad+=1; print('MISMATCH',inp,options,'edit',n,kind,'exit',a,b,'full' if full else 'patched',D,flush=True)
        for w in('out','fresh'): shutil.copy(D+'/'+w,'%s/bad%d-%s'%(D,bad,w)) if os.path.exists(D+'/'+w) else 0
        for o,p in objs: shutil.copy(p,'%s/bad%d-%s'%(D,bad,os.path.basename(p)))
subprocess.run([ld,'--stop','--socket',D+'/s']); rc=daemon.wait()
kinds=sorted({k for k,_ in stats if k!='refused'}); print(inp,' '.join(options),'seed',seed,'edits',n,'mismatches',bad,'refused',stats['refused',''],'daemon exit',rc,'|',' '.join('%s %d/%d'%(k,stats[k,'patched'],stats[k,'patched']+stats[k,'full']) for k in kinds))
if not bad: shutil.rmtree(D)
sys.exit(bad!=0 or rc!=0)
