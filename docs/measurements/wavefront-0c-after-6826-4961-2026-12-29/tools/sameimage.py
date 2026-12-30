#!/usr/bin/env python3
# sameimage.py TREE: buster-cc of TREE linked as shipped and as a profile needs it, without -Wl,--strip-debug, from one object: digests of each segment that is loaded, of the program headers and of the
# functions' names with their addresses. They have to be the same, so that a profile of the second is one of the first.
import sys,subprocess,glob,os,hashlib,struct,tempfile
T=sys.argv[1]; O=tempfile.mkdtemp(dir='/dev/shm')+'/'; CL=glob.glob(os.path.expanduser('~/.cache/buster/toolchain/*/llvm-*/bin/clang'))[0]
H=subprocess.run(['./build.sh','print-host-flags'],cwd=T,capture_output=True,env={**os.environ,'BUSTER_HOST_ARCH':os.environ.get('ARCH','znver5')}).stdout.decode().split('\0')[:-1]
fl=lambda k:[l for l in open(T+'/src/buster/app/drivers.flags') if l.startswith('buster-cc '+k+' ')][0].split()[2:]
subprocess.run([CL]+H+fl('compile')+['-Isrc','-c','src/buster/app/cc.c','-o',O+'cc.o'],cwd=T,check=True); R=[]
for n,L in (('shipped',fl('link')),('for a profile',[x for x in fl('link') if x!='-Wl,--strip-debug'])):
    p=O+'buster-cc'; subprocess.run([CL]+H+[O+'cc.o','-o',p]+L,cwd=T,check=True); d=open(p,'rb').read(); sha=lambda b:hashlib.sha256(b).hexdigest()[:16]
    off,=struct.unpack_from('<Q',d,32); n_ph,=struct.unpack_from('<H',d,56); seg=[]
    for i in range(n_ph):
        t,f,o,v,_,fs,ms,al=struct.unpack_from('<IIQQQQQQ',d,off+56*i)
        if t==1: b=bytearray(d[o:o+fs]); (o==0) and b.__setitem__(slice(40,48),bytes(8)); (o==0) and b.__setitem__(slice(60,64),bytes(4)); seg.append(('R' if f&4 else '')+('W' if f&2 else '')+('X' if f&1 else '')+' %#x+%#x '%(v,ms)+sha(bytes(b)))
    nm='\n'.join(sorted(l for l in subprocess.run(['nm',p],capture_output=True,text=True).stdout.split('\n') if l[17:18] in 'tTwW'))
    lines=subprocess.run(['readelf','-SW',p],capture_output=True,text=True).stdout.count(' .debug_line '); R.append((seg,sha(d[off:off+56*n_ph]),sha(nm.encode()))); print(n,'|',len(d),'bytes, file',hashlib.sha256(d).hexdigest()); print('   segments:','; '.join(seg)); print('   program headers',R[-1][1],'| functions and addresses',R[-1][2],'| line table','yes' if lines else 'no')
print('the loaded image is the same' if R[0]==R[1] else 'THE IMAGES DIFFER'); sys.exit(0 if R[0]==R[1] else 1)
