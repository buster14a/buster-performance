# plant-faults.py TREE: each of planted_faults.py's faults planted in TREE in turn, the tree built and test-tape run:
# "caught" where the test fails, "MISSED" where it passes. The tree is restored and rebuilt at the end.
import subprocess, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from planted_faults import M
R=sys.argv[1]   # buster's work tree, built once (./build.sh --config Release)
out=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'results.txt'),'w')
for name, f, old, new in M:
    p=os.path.join(R,f); s=open(p).read()
    if s.count(old)!=1:
        out.write("NOT PLANTED (%d places): %s\n" % (s.count(old), name)); out.flush(); continue
    open(p,'w').write(s.replace(old,new,1))
    b=subprocess.run(['./build.sh','--config','Release'],cwd=R,capture_output=True,text=True)
    if b.returncode!=0:
        out.write("BUILD FAILED: %s: %s\n" % (name, (b.stdout+b.stderr)[-300:].replace('\n',' | ')))
    else:
        try:
            t=subprocess.run(['./build/compiler','test-tape'],cwd=R,capture_output=True,text=True,timeout=300)
            msg=(t.stderr.strip().split('\n')[0] if t.stderr.strip() else '')[:230]
            out.write("%s: %s%s\n" % ("caught" if t.returncode!=0 else "MISSED", name, (" -> "+msg) if t.returncode!=0 else ""))
        except subprocess.TimeoutExpired:
            out.write("caught (hung): %s\n" % name)
    out.flush()
    open(p,'w').write(s)
subprocess.run(['./build.sh','--config','Release'],cwd=R,capture_output=True,text=True)
out.write("done\n"); out.close()
