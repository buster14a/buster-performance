# mk.py LINE OUT: three edits of one object of a link that merging changes: OUT/{shared,constant,grown}/{a,b}.o and object, its path.
# shared: a letter of a string literal that another object has too. constant: a byte of a mergeable constant.
# grown: one more letter in the last string of an object's literals, by llvm-objcopy or objcopy, so that no other string moves.
import os,struct,subprocess,sys,shutil
line,out=sys.argv[1:3]; objs=[l for l in open(line).read().split('\n') if l.endswith('.o') and '/inputs/' in l]
def sections(d):
    off=struct.unpack_from('<Q',d,40)[0]; n,x=struct.unpack_from('<HH',d,60); S=[struct.unpack_from('<IIQQQQIIQQ',d,off+64*i) for i in range(n)]
    return [(d[S[x][4]+s[0]:].split(b'\0',1)[0].decode(),s) for s in S]
tool=shutil.which('llvm-objcopy') or shutil.which('objcopy'); where={}; files={}
for o in objs:
    d=open(o,'rb').read(); files[o]=d
    for name,s in sections(d):
        if name=='.rodata.str1.1' and s[2]&0x32==0x32:
            for t in set(d[s[4]:s[4]+s[5]].split(b'\0')): where.setdefault(t,set()).add(o)
def put(kind,o,a,b):
    v=out+'/'+kind; os.makedirs(v,exist_ok=True); open(v+'/object','w').write(o); open(v+'/a.o','wb').write(a); open(v+'/b.o','wb').write(b); print(kind,o.split('/')[-1],len(a),len(b))
done=set()
for o in objs[len(objs)//2:]+objs[:len(objs)//2]:
    d=files[o]
    for name,s in sections(d):
        body=d[s[4]:s[4]+s[5]] if s[1]!=8 else b''
        if name=='.rodata.str1.1' and s[2]&0x32==0x32 and body.endswith(b'\0'):
            if 'shared' not in done:
                at=0
                for t in body[:-1].split(b'\0'):
                    new=t[:2]+bytes([t[2]^1])+t[3:] if len(t)>4 else t
                    if len(t)>4 and len(where[t])>1 and new not in where and new.isascii():
                        b=bytearray(d); b[s[4]+at+2]^=1; put('shared',o,d,bytes(b)); done.add('shared'); break
                    at+=len(t)+1
            last=body[:-1].rsplit(b'\0',1)[-1]
            if 'grown' not in done and len(last)>4 and len(where[last])==1 and last+b'x' not in where:
                w='/dev/shm/mk-%d'%os.getpid(); open(w,'wb').write(body[:-1]+b'x\0'); subprocess.run([tool,o,w+'.a'],check=True)
                subprocess.run([tool,'--update-section',name+'='+w,o,w+'.b'],check=True); a,b=open(w+'.a','rb').read(),open(w+'.b','rb').read()
                for e in ('','.a','.b'): os.remove(w+e)
                put('grown',o,a,b); done.add('grown')
        if name.startswith('.rodata.cst') and s[2]&0x12==0x12 and 'constant' not in done and body:
            b=bytearray(d); b[s[4]+1]^=0x10; put('constant',o,d,bytes(b)); done.add('constant')
print(line.split('/')[-1],'made',sorted(done))
