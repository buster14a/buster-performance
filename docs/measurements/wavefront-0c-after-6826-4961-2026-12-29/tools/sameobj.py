#!/usr/bin/env python3
# sameobj.py BASE HEAD OUT [--self-test]: whether two builds of buster-opt make the same objects, and programs, of buster#5520's runtime profile: speedtest1 with sqlite3.c, radbin and Lua, at -O2,
# -O1 and -O2 -march=x86-64-v3 (radbin's intrinsics need the baseline). A unit counts only if both compiles exit 0 and each leaves an object that wasn't there before; anything else ends the run with
# exit status 1. The objects are linked by the pinned clang and its lld, and the programs compared. OUT has the digests of both compilers, the linker, the sources, the flags and the programs.
import subprocess,os,sys,hashlib,glob,tempfile
W=os.environ.get('WF_ROOT','/root/w'); B,H,out=sys.argv[1:4]; T=tempfile.mkdtemp(prefix='sameobj-',dir='/dev/shm')
CL=glob.glob(os.path.expanduser('~/.cache/buster/toolchain/*/llvm-*/bin/clang'))[0]; LD=os.path.join(os.path.dirname(CL),'ld.lld')
rd=lambda c,e:[x.decode() for x in open(f'{W}/args/{c}.{e}','rb').read().split(b'\0')[:-1]]; sha=lambda b:hashlib.sha256(b).hexdigest(); fsha=lambda p:sha(open(p,'rb').read())
S=f'{W}/inputs/corpus/sqlite'; SPEED=os.environ.get('SPEEDTEST1','/dev/shm/rt/speedtest1.c')
P=[('speedtest1',['-w','-DSQLITE_THREADSAFE=0','-I'+S],[SPEED,S+'/sqlite3.c'],T,['-lm']),
   ('radbin',[f for f in rd('radbin','flags') if f not in('-c','-O0')],rd('radbin','units'),open(f'{W}/args/radbin.cwd').read().strip(),['-lm','-lpthread','-ldl','-lrt']),
   ('lua',[f for f in rd('lua33','flags') if f not in('-c','-O0')],[u for u in rd('lua33','units') if os.path.basename(u)!='luac.c'],T,['-lm','-ldl'])]
def compile_one(driver,args,unit,obj,cwd):
    """the object's bytes, or None with the reason"""
    if os.path.exists(obj): os.remove(obj)
    r=subprocess.run([driver,'-c']+args+[unit,'-o',obj],cwd=cwd,capture_output=True)
    if r.returncode!=0: return None,f'exit {r.returncode}: '+r.stderr.decode(errors='replace')[:200]
    if not os.path.isfile(obj) or os.path.getsize(obj)<64: return None,'exit 0 and no object'
    d=open(obj,'rb').read(); return (d,None) if d[:4]==b'\x7fELF' else (None,'the output is no ELF file')
def same_unit(a,b,args,unit,name,cwd):
    """(equal, the head's digest, what is wrong)"""
    x,ex=compile_one(a,args,unit,f'{T}/a.{name}.o',cwd); y,ey=compile_one(b,args,unit,f'{T}/b.{name}.o',cwd)
    if x is None or y is None: return False,'',f'base {ex or "ok"}, head {ey or "ok"}'
    return x==y,sha(y),None if x==y else 'the objects differ'
if '--self-test' in sys.argv:
    bad=T+'/bad.c'; open(bad,'w').write('int f(void) { return nowhere; }\n'); good=T+'/good.c'; open(good,'w').write('int f(void) { return 3; }\n')
    one=T+'/one.c'; open(one,'w').write('int f(void) { return 4; }\n'); silent=T+'/silent'; open(silent,'w').write('#!/bin/sh\nexit 0\n'); os.chmod(silent,0o755)
    other=T+'/other'; open(other,'w').write(f'#!/bin/sh\nfor a do shift; [ "$a" = {good} ] && a={one}; set -- "$@" "$a"; done\nexec {H} "$@"\n'); os.chmod(other,0o755)
    r={'both compilers fail':same_unit(B,H,[],bad,'t',T),'a compiler that writes nothing':same_unit(B,silent,[],good,'t',T),'both write nothing':same_unit(silent,silent,[],good,'t',T),'another object':same_unit(B,other,[],good,'t',T),'the same':same_unit(B,H,[],good,'t',T)}
    for k,v in r.items(): print(f'{k}: {"same" if v[0] else "refused"} ({v[2] or v[1][:16]})')
    ok=[v[0] for v in r.values()]==[False,False,False,False,True]; print('self-test:','right' if ok else 'WRONG'); sys.exit(0 if ok else 1)
bad=0; L=[f'base\t{B}\t{fsha(B)}',f'head\t{H}\t{fsha(H)}',f'linker\t{subprocess.run([LD,"--version"],capture_output=True,text=True).stdout.strip()}\t{fsha(LD)}']
for name,fl,us,cwd,lib in P:
    L.append(f'sources of {name}\t{len(us)}\t'+sha(''.join(fsha(os.path.join(cwd,u)) for u in us).encode())); L.append(f'flags of {name}\t'+' '.join(fl).replace(W,'$W'))
L.append('level\tprogram\tunits\tsame objects\tsha256 of the object digests\tsame program\tsha256 of the program')
for lv in (['-O2'],['-O1'],['-O2','-march=x86-64-v3']):
    for name,fl,us,cwd,lib in P:
        if name=='radbin' and len(lv)>1: continue
        same=0; ds=[]; names=[f'{i}' for i in range(len(us))]
        for i,u in enumerate(us):
            ok,d,why=same_unit(B,H,lv+fl,u,names[i],cwd); same+=ok; ds.append(d)
            if why: print('  ',name,' '.join(lv),os.path.basename(u),why)
        prog=[]
        for arm in 'ab':
            p=f'{T}/{name}'; os.path.exists(p) and os.remove(p); r=subprocess.run([CL,'-fuse-ld=lld','-no-pie','-Wl,--build-id=none']+[f'{arm}.{n}.o' for n in names]+['-o',p]+lib,cwd=T,capture_output=True,text=True)
            prog.append(fsha(p) if r.returncode==0 and os.path.exists(p) else None); r.returncode and print('  ',name,'link',r.stderr[:300])
        linked=prog[0] is not None and prog[0]==prog[1]; bad+=(same!=len(us))+(not linked)
        L.append('\t'.join(map(str,(' '.join(lv),name,len(us),same,sha(''.join(ds).encode())[:16],'yes' if linked else 'NO',prog[1])))); print(L[-1],flush=True)
open(out,'w').write('\n'.join(L)+'\n'); print('all the same' if bad==0 else f'{bad} DIFFER OR FAILED'); sys.exit(0 if bad==0 else 1)
