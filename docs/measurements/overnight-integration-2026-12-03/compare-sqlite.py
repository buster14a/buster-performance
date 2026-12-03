"""Compare completed SQLite testrunner databases by upstream script name."""
import argparse, csv, sqlite3, sys
from pathlib import Path

def passed(path):
    cn=sqlite3.connect(Path(path).resolve().as_uri()+"?mode=ro",uri=True)
    try:
        return {name:(state,ntest,nerr) for name,state,ntest,nerr in cn.execute("select displayname,state,ntest,nerr from jobs order by displayname")}
    finally:
        cn.close()

def compare(name, left, right):
    assert left[0]==right[0]=="done" and left[2]==right[2]==0, (name,left,right)
    assert name.endswith("/crash.test") or left[1]==right[1], (name,left,right)

args=argparse.ArgumentParser()
args.add_argument("--reference", required=True)
args.add_argument("--reference-retry")
args.add_argument("--matched-reference")
args.add_argument("candidate", nargs="+")
opt=args.parse_args()
ref=passed(opt.reference)
if opt.reference_retry:
    fixed=passed(opt.reference_retry)
    assert set(fixed)=={name for name,value in ref.items() if value[0]=="failed"}
    ref.update(fixed)
if opt.matched_reference:
    matched=passed(opt.matched_reference)
    for name in ["test/dbpagefault.test","test/malloc.test","test/mallocD.test","test/pagerfault.test"]:
        assert matched[name][0]=="done" and matched[name][2]==0
        ref[name]=matched[name]
assert len(ref)==1451 and all(v[0]=="done" and v[2]==0 for v in ref.values())
observed={}
for path in opt.candidate:
    for name,value in passed(path).items():
        if name in observed:
            compare(name,observed[name],value)
        observed[name]=value
assert ref.keys()==observed.keys(), (len(ref),len(observed),sorted(ref.keys()-observed.keys()))
out=csv.writer(sys.stdout,delimiter="\t",lineterminator="\n")
out.writerow(["name","reference_tests","candidate_tests","errors"])
for name in sorted(ref):
    compare(name,ref[name],observed[name])
    out.writerow([name,ref[name][1],observed[name][1],observed[name][2]])
