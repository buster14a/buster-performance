#!/usr/bin/env python3
# var3.py LIST [names]: variants of the working tree's generator (each a list of edits), built as the callgrind
# harness and counted on sqlite3.c's token stream: the program's total and tape_cc_expr's own instructions,
# against main's (580cfc785: the same harness built from its sources).
import subprocess, sys, shutil, re, collections
ROOT='/tmp/claude-0/var'
MAIN_TOTAL=217038966; MAIN_EXPR=10969598
def count(tag, edits, base='/home/user/buster/src'):
    shutil.rmtree(ROOT+'/src', ignore_errors=True); shutil.copytree(base, ROOT+'/src')
    for f,old,new in edits:
        p=ROOT+'/src/buster/compiler/'+f; s=open(p).read()
        if s.count(old)!=1: return '%s: text occurs %d times: %s'%(tag,s.count(old),old[:60])
        open(p,'w').write(s.replace(old,new))
    r=subprocess.run(['clang','-O3','-g','-march=haswell','-I'+ROOT+'/src','-fwrapv','-funsigned-char','-fno-strict-aliasing','-w','/home/user/work/gen/gen_main_cg.c','-o',ROOT+'/g-'+tag],capture_output=True,text=True)
    if r.returncode: return tag+': build failed '+r.stderr[:300]
    subprocess.run(['valgrind','--tool=callgrind','--callgrind-out-file='+ROOT+'/cg-'+tag+'.out',ROOT+'/g-'+tag,'/home/user/work/gen/sq-bench/sqlite3.i','-o','/dev/null'],capture_output=True)
    out=subprocess.run(['callgrind_annotate','--threshold=100',ROOT+'/cg-'+tag+'.out'],capture_output=True,text=True).stdout
    total=0; expr=0
    for l in out.splitlines():
        m=re.match(r'\s*([\d,]+) \(100\.0%\)\s+PROGRAM TOTALS',l)
        if m: total=int(m.group(1).replace(',',''))
        m=re.match(r'\s*([\d,]+) \(\s*[\d.]+%\)\s+\S*c_tape_expr\.c:tape_cc_expr\b',l)
        if m: expr+=int(m.group(1).replace(',',''))
    return '%-22s total %.3f M (%+.0f K vs main); tape_cc_expr %.3f M (%+.0f K vs main)'%(tag,total/1e6,(total-MAIN_TOTAL)/1e3,expr/1e6,(expr-MAIN_EXPR)/1e3)
variants=eval(open(sys.argv[1]).read())
for tag,edits in variants:
    if len(sys.argv)>2 and tag not in sys.argv[2:]: continue
    print(count(tag,edits)); sys.stdout.flush()
