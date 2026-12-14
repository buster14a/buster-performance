#!/usr/bin/env python3
# var.py: variants of the working tree's generator, each built as the callgrind harness and counted on sqlite3's stream.
import subprocess, sys, shutil, re, collections, os
ROOT='/tmp/claude-0/var'
def count(tag, edits):
    shutil.rmtree(ROOT+'/src', ignore_errors=True); shutil.copytree('/home/user/buster/src', ROOT+'/src')
    for f,old,new in edits:
        p=ROOT+'/src/buster/compiler/'+f; s=open(p).read()
        if s.count(old)!=1: return '%s: text occurs %d times: %s'%(tag,s.count(old),old[:50])
        open(p,'w').write(s.replace(old,new))
    r=subprocess.run(['clang','-O3','-g','-march=haswell','-I'+ROOT+'/src','-fwrapv','-funsigned-char','-fno-strict-aliasing','-w','/home/user/work/gen/gen_main_cg.c','-o',ROOT+'/g-'+tag],capture_output=True,text=True)
    if r.returncode: return tag+': build failed '+r.stderr[:200]
    subprocess.run(['valgrind','--tool=callgrind','--callgrind-out-file='+ROOT+'/cg-'+tag+'.out',ROOT+'/g-'+tag,'/home/user/work/gen/sq-bench/sqlite3.i','-o','/dev/null'],capture_output=True)
    out=subprocess.run(['callgrind_annotate',ROOT+'/cg-'+tag+'.out'],capture_output=True,text=True).stdout
    d=collections.Counter()
    for l in out.splitlines():
        m=re.match(r'\s*([\d,]+) \(\s*[\d.]+%\)\s+(\S+?):(\S+)', l)
        if m: d[m.group(3).split(' ')[0]]+=int(m.group(1).replace(',',''))
    tot=sum(d.values())
    return '%-14s total %.3f M (%+.0f K vs main 215.225); tape_cc_expr %.3f M (%+.0f K vs main 12.102)'%(tag,tot/1e6,(tot-215225000)/1e3,d['tape_cc_expr']/1e6,(d['tape_cc_expr']-12102484)/1e3)
variants=eval(open(sys.argv[1]).read())
for tag,edits in variants:
    if len(sys.argv)>2 and tag not in sys.argv[2:]: continue
    print(count(tag,edits)); sys.stdout.flush()
