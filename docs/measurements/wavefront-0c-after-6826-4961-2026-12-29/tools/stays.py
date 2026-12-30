#!/usr/bin/env python3
# stays.py BUILD ROW: what a build with wf_hx_debug says of the declarations that stay, by their shape
import subprocess,sys,os,re,collections
W=os.environ['WF_SCRATCH']; b,c=sys.argv[1:3]
fl=[x.decode() for x in open(f'{W}/args/{c}.flags','rb').read().split(b'\0')[:-1]]
r=subprocess.run([f'{W}/bin/{b}/buster-cc']+fl+[f'/dev/shm/hh/only_{c}.c','-o','/dev/shm/zz.o'],capture_output=True).stderr.decode('latin-1')
L=[x for x in re.split(r'^HXU ',r,flags=re.M)[1:]]
C=collections.Counter(); E={}
for x in L:
    v,s,t=x.split(' ',2); t=re.sub(r'/\*.*?\*/|//[^\n]*','',t,flags=re.S); t=' '.join(t.split())
    k=re.match(r'(typedef struct|typedef union|typedef enum|typedef|struct|union|enum|extern|static|[A-Za-z_]\w*|.)',t); k=k.group(1) if k else t[:12]
    if k in('extern','typedef'):
        m=re.search(r'\b(__[A-Z]\w+|__attribute__|__asm__)',t); k+=' '+(m.group(1) if m else '')
    C[(v,s,k)]+=1; E.setdefault((v,s,k),t[:150])
print(c,len(L),'stay (verdict 1 stays, 2 unknown, 3 partly; state)')
for k,n in C.most_common(46): print('%5d %s %s %-26s %s'%(n,k[0],k[1],k[2],E[k]))
