#!/usr/bin/env python3
# protected.py NAME=BINARY...: what is read-only in each buster-cc's memory when a compile that started glibc (a message) and one that didn't end, by section, from /proc/PID/maps
import sys,subprocess,re,time,os,tempfile
T=tempfile.mkdtemp(dir='/dev/shm')+'/'; open(T+'no.c','w').write('int f(void) { return y; }\n'); open(T+'ok.c','w').write('int x;\n')
SEC=['.tdata','.init_array','.fini_array','.data.rel.ro','.got','.got.plt','.data','.rodata','.eh_frame','.text','.bss']
def maps(b,f):
    p=subprocess.Popen(['strace','-f','-qq','-o',T+'st','-e','trace=mprotect,exit_group','-e','inject=exit_group:delay_enter=700000',b,'-c',T+f,'-o',T+'x.o'],stderr=subprocess.DEVNULL)
    time.sleep(.35); k=subprocess.run(['pgrep','-P',str(p.pid)],capture_output=True,text=True).stdout.split(); m=open('/proc/%s/maps'%k[0]).read(); p.wait()
    return [(int(a,16),int(z,16),r) for a,z,r in re.findall(r'^([0-9a-f]+)-([0-9a-f]+) (\S+)',m,re.M)],p.returncode,[l.strip() for l in open(T+'st') if 'mprotect' in l]
for a in sys.argv[1:]:
    n,b=a.split('=',1); s={}
    for l in subprocess.run(['readelf','-SW',b],capture_output=True,text=True).stdout.split('\n'):
        x=re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)',l)
        if x and int(x[2],16): s[x[1]]=(int(x[2],16),int(x[3],16))
    h=subprocess.run(['readelf','-lW',b],capture_output=True,text=True).stdout; print('==',n,'|',h.count('  LOAD '),'segments to load |','GNU_RELRO' if 'GNU_RELRO' in h else 'no GNU_RELRO header')
    for f,w in (('ok.c','no message, glibc not started'),('no.c','a message, glibc started')):
        m,rc,mp=maps(b,f); r=lambda x:{p[:3] for u,v,p in m if u<x[0]+max(x[1],1) and x[0]<v}
        print('  %-30s exit %d, mprotect: %s'%(w,rc,re.sub(r'^\d+ +','',mp[0]) if mp else 'none')); print('     '+'  '.join('%s %s'%(k,'/'.join(sorted(r(s[k])))) for k in SEC if k in s))
