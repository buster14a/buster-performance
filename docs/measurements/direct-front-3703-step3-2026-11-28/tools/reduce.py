#!/usr/bin/env python3
# reduce.py FILE [tokdump options...]: shrinks FILE while head and base both give whole streams that differ (or, with
# --leave SIDE, while only SIDE leaves). Lines first, then bytes. Writes FILE.min.
import subprocess, sys, os
D='/scratch/dev'
F='/scratch/fuzz'
args=sys.argv[1:]
mode='differ'
if '--leave' in args:
    i=args.index('--leave'); mode=args[i+1]; del args[i:i+2]
path=args[0]; opts=args[1:]
tmp=path+'.try.c'
def run(tool, data):
    open(tmp,'wb').write(data)
    try:
        out=subprocess.run(['setarch','x86_64','-R',D+'/tokdump-'+('oracle' if tool=='base' else tool),'--noplace','-I',F+'/inc']+opts+[tmp],capture_output=True,timeout=5).stdout
    except subprocess.TimeoutExpired:
        return None
    return out
def interesting(data):
    h=run('head',data); b=run('base',data)
    if h is None or b is None: return False
    hl=h.strip().split(b'\n')[-1]; bl=b.strip().split(b'\n')[-1]
    hw=hl.endswith(b'bail -'); bw=bl.endswith(b'bail -')
    if mode=='differ': return hw and bw and h!=b
    if mode=='head': return (not hw) and bw
    if mode=='base': return hw and (not bw)
    return False
def ddmin(units, join):
    n=2
    while len(units)>=2:
        chunk=max(1,len(units)//n)
        reduced=False
        for i in range(0,len(units),chunk):
            cand=units[:i]+units[i+chunk:]
            if interesting(join(cand)):
                units=cand; n=max(n-1,2); reduced=True; break
        if not reduced:
            if chunk==1: break
            n=min(n*2,len(units))
    return units
data=open(path,'rb').read()
if not interesting(data):
    print('not interesting as given'); sys.exit(1)
lines=data.split(b'\n')
lines=ddmin(lines, lambda u: b'\n'.join(u))
data=b'\n'.join(lines)
if len(data) < 4000:
    chars=[bytes([c]) for c in data]
    chars=ddmin(chars, lambda u: b''.join(u))
    data=b''.join(chars)
open(path+'.min','wb').write(data)
os.remove(tmp)
print(len(data),'bytes:'); sys.stdout.flush()
sys.stdout.buffer.write(data[:1500]+b'\n')
