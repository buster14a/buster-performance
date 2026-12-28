# Size and bytes of the object `o` in each case that clang and OURS accept, against clang's.
import struct,subprocess,sys,os,concurrent.futures as F
def obj(path):
    d=open(path,'rb').read(); shoff,=struct.unpack_from('<Q',d,40); n,sx=struct.unpack_from('<HH',d,60)
    sh=[struct.unpack_from('<IIQQQQIIQQ',d,shoff+64*i) for i in range(n)]
    for s in sh:
        if s[1]==2:
            st=sh[s[6]]
            for k in range(s[5]//24):
                nm,info,oth,shn,val,sz=struct.unpack_from('<IBBHQQ',d,s[4]+24*k)
                e=d.index(b'\0',st[4]+nm); name=d[st[4]+nm:e].decode()
                if (name=='o' or name.endswith('.o') or name.startswith('o.')) and (info&15)==1 and 0<shn<n:
                    t=sh[shn]; return sz,(b'\0'*sz if t[1]==8 else d[t[4]+val:t[4]+val+sz])
    return None
ix=[l.rstrip('\n').split('\t') for l in open('index.txt')]
def ok(n): return {l.split(' ')[0] for l in open(n+'.txt') if l.split(' ')[1]=='0'}
name,cmd=sys.argv[1],sys.argv[2:]
ids=[x for x in ix if x[0] in ok('clang')&ok(name)]
def one(x):
    a,b=f'/dev/shm/v{name}{x[0]}.a',f'/dev/shm/v{name}{x[0]}.b'
    subprocess.run(['clang','-w','-c',f'c{x[0]}.c','-o',a]); subprocess.run(cmd+['-w','-c',f'c{x[0]}.c','-o',b])
    r=obj(a),obj(b); os.remove(a); os.remove(b); return x,r
bad=0; none=0
with F.ThreadPoolExecutor(8) as p:
    for x,(a,b) in p.map(one,ids):
        if a is None or b is None: none+=1
        elif a!=b: bad+=1; print(x,'clang',a[0],a[1].hex()[:48],'ours',b[0],b[1].hex()[:48]) if bad<25 else 0
print(name,'compared',len(ids)-none,'without the object',none,'different',bad)
