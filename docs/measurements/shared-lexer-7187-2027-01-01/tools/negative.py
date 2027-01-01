#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Exercise the readers on corruptions of real samples, always in a separate temporary directory."""
import hashlib, json, shutil, subprocess, sys, tempfile
from pathlib import Path
if not __debug__:
    raise RuntimeError("Run without -O")

def test(root):
    def run(name,reason=None):
        dest=root.parent/("calculation-"+name)
        p=subprocess.run([sys.executable,"-B","tools/recheck.py",dest],cwd=root,text=True,capture_output=True)
        if reason is None:
            assert p.returncode==0,p.stderr
        else:
            assert p.returncode!=0 and reason in p.stderr,(name,p.returncode,p.stderr[-700:])
        print(("matched" if reason is None else "rejected"),name,flush=True)
    def replace(name,file,before,after,reason):
        path=root/file
        t=path.read_text()
        assert before in t
        path.write_text(t.replace(before,after,1))
        run(name,reason)
        path.write_text(t)
    run("unchanged")
    path="checks/packed-entry.tsv"
    line=(root/path).read_text().splitlines()[1]
    result=line.split("\t")
    result[3]=hex(int(result[3],16)+1)
    replace("different-runtime-lexer",path,line,"\t".join(result),"a[address] == b[address]")
    replace("missing-specialization","checks/front.tsv","wf_cc_compile\t12","wf_cc_compile\t0","int(r[\"cc\"])>0")
    replace("second-IR-lexer","checks/ir-owners.txt","wf_lex_tile_core\t1\t0","wf_lex_tile_core\t1\t1","194")
    f="checks/matrix/packed-results/plain/results_no_w.tsv"
    cols=(root/f).read_text().splitlines()
    ix=cols[0].split("\t").index("opt_obj_sha256")
    sample=next(l for l in cols if len(l.split("\t")[ix])==64)
    new=sample.split("\t")
    new[ix]="0"*64
    replace("changed-object",f,sample,"\t".join(new),'r["cc_"+c]==r["opt_"+c]')
    replace("misaligned-counter-stack","counters/packed2/run-meta-packed2-tiny-G1-c0-8.txt",
            "stack=11/289","stack=10/280","expected in mt.splitlines()")
    replace("new-output-for-pmu","counters/packed2/run-meta-packed2-tiny-G1-c0-8.txt",
            "out_state=existing","out_state=new","expected in mt.splitlines()")
    replace("wrong-ELF-size","checks/sizes.tsv","6984656","6984657","-65616")
    replace("wrong-counter","counters/packed2/raw-perf-packed2-tiny-G1-c0-8.jsonl",'"event" : "cycles:u"','"event" : "cycles:k"','j["event"]==event')
    replace("wrong-copy","ctest/p0-G1/events.txt","copy=0 arm=opt","copy=1 arm=opt","next(stream) ==")
    replace("truncated-PC-count","trace/raw/packed.pcs","\t1\n","\t0\n","num>0")
    replace("wrong-trial-mode","sweeps/packed2/manifest","--wf-opt+-O2","-O2","hdr[2+i*2:4+i*2]==setting")
    replace("wrong-order","sweeps/packed2/results/raw/p0-sqlite3.raw",
            "sample round=1 slot=0 label=main prev=head","sample round=1 slot=0 label=main prev=main","alternating-sets predecessor")
    f=root/"sweeps/lean2/results/raw/p2112-ctest220-again.raw"
    f.rename(f.parent.parent/f.name)
    run("missing-required-retest","MISSING REQUIRED RETEST")
    (f.parent.parent/f.name).rename(f)
    f=root/"small/runs/packed0/tiny/p0/attempt-1-n2/raw.txt"
    m=f.parent/"meta.json"
    old=f.read_bytes()
    orig=m.read_bytes()
    change=old.replace(b"sample round=1 order=F set=0 slot=0",b"sample round=1 order=R set=0 slot=0",1)
    assert change!=old
    f.write_bytes(change)
    meta=json.loads(orig)
    meta["raw_sha256"]=hashlib.sha256(change).hexdigest()
    m.write_text(json.dumps(meta))
    run("wrong-tiny-schedule-with-updated-digest","schedule/predecessor/state mismatch")
    f.write_bytes(old)
    m.write_bytes(orig)
    replace("tiny-stack-bytes","small/runs/packed2/ctest220/p528/attempt-1-n2/meta.json",
            '"--pad-bytes",\n    "49"','"--pad-bytes",\n    "40"','assert sub==')
    replace("tiny-stack-pointers","small/runs/packed2/ctest220/p528/attempt-1-n2/meta.json",
            '"--pad-ptrs",\n    "2"','"--pad-ptrs",\n    "1"','assert sub==')
    replace("wrong-fault-count","small/runs/packed0/tiny/p0/decision.json",
            '"deciding_faults_delta": -2.0','"deciding_faults_delta": 0.0','decision["deciding_faults_delta"]')
    run("restored")

with tempfile.TemporaryDirectory() as work:
    src=Path(__file__).resolve().parents[1]
    copy=Path(work)/"record"
    shutil.copytree(src,copy)
    test(copy)
