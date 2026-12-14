# plant-faults.py TREE [LIST]: each of a list's faults (planted_faults.py's, or LIST.py's: planted_faults_nested)
# planted in TREE in turn, the tree built and test-tape run: "caught" where the test fails, "MISSED" where it passes.
# The tree is restored and rebuilt at the end. The outcomes go to results.txt beside this script (results-LIST.txt).
import subprocess, sys, os, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
L=sys.argv[2] if len(sys.argv) > 2 else 'planted_faults'
M=importlib.import_module(L).M
R=sys.argv[1]   # buster's work tree, built once (./build.sh --config Release)
out=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'results.txt' if L == 'planted_faults' else 'results-%s.txt' % L),'w')
for name, f, old, new in M:
    # (A fault may be edits in several files: each a (file, old, new) of the tuples.)
    edits = list(zip(f, old, new)) if isinstance(f, tuple) else [(f, old, new)]
    texts = {e[0]: open(os.path.join(R, e[0])).read() for e in edits}
    places = [texts[e[0]].count(e[1]) for e in edits]
    if places != [1] * len(edits):
        out.write("NOT PLANTED (%s places): %s\n" % (places, name)); out.flush(); continue
    planted = dict(texts)
    for e in edits:
        planted[e[0]] = planted[e[0]].replace(e[1], e[2], 1)
    for path, text in planted.items():
        open(os.path.join(R, path), 'w').write(text)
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
    for path, text in texts.items():
        open(os.path.join(R, path), 'w').write(text)
subprocess.run(['./build.sh','--config','Release'],cwd=R,capture_output=True,text=True)
out.write("done\n"); out.close()
