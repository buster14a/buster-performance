#!/usr/bin/env python3
# fault.py: each planted fault applied in turn to a copy of the sources; test-tape built from the copy and run.
# A fault is caught where test-tape fails. Prints a line a fault.
import subprocess, sys, os, time
ROOT='/tmp/claude-0/fault7'
D=ROOT+'/src/buster/compiler/'
VF="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni".split()
def build_run():
    r=subprocess.run(['clang','-O0']+VF+['-I'+ROOT+'/src','-fwrapv','-funsigned-char','-fno-strict-aliasing','-w','/home/user/work/int/tt_main.c',D+'c_tape.c',D+'c_tape_g.c','-o',ROOT+'/tt'],capture_output=True,text=True)
    if r.returncode!=0: return 'BUILD FAILED: '+r.stderr[:300]
    try:
        r=subprocess.run([ROOT+'/tt'],capture_output=True,text=True,timeout=120)
    except subprocess.TimeoutExpired:
        return 'caught (test-tape hangs)'
    last=(r.stdout+r.stderr).strip().splitlines()
    fails=[l for l in last if 'test-tape:' in l and ('expected' in l or 'answered' in l or 'differs' in l or 'wrote' in l or 'loaded' in l)]
    if r.returncode!=0:
        return 'caught: exit %d; %s'%(r.returncode, (fails[0][:150] if fails else (last[-1][:150] if last else '')))
    return 'MISSED (test-tape passes)'
faults=eval(open(sys.argv[1]).read())
only=sys.argv[2:] 
for name,fname,old,new in faults:
    if only and name not in only: continue
    path=D+fname
    text=open(path).read()
    if text.count(old)!=1:
        print('%-6s %s: the text to change occurs %d times'%(name,fname,text.count(old))); sys.stdout.flush(); continue
    open(path,'w').write(text.replace(old,new))
    try:
        res=build_run()
    finally:
        open(path,'w').write(text)
    print('%-6s %s'%(name,res)); sys.stdout.flush()
