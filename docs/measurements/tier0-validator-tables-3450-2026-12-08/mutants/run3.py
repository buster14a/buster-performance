# run.py TREE OUT [FIRST [LAST]]: each planted fault of mutants.py in TREE's typed_stream.c, built Develop and run by
# test-tier0; OUT/status.txt gets a line a fault: killed (the tests fail), survived, or build failed.
import sys, subprocess, os, importlib.util
tree, out = sys.argv[1], sys.argv[2]
first = int(sys.argv[3]) if len(sys.argv) > 3 else 0
spec = importlib.util.spec_from_file_location('mutants', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'mutants3.py'))
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
last = int(sys.argv[4]) if len(sys.argv) > 4 else len(m.M)
path = os.path.join(tree, 'src/buster/compiler/typed_stream.c')
clean = open(path).read()
os.makedirs(out, exist_ok=True)
bad = [name for name, old, new in m.M if clean.count(old) != 1]
if bad:
    print('not once in the file:', bad); sys.exit(1)
status = open(os.path.join(out, 'status.txt'), 'a')
try:
    for k in range(first, last):
        name, old, new = m.M[k]
        open(path, 'w').write(clean.replace(old, new))
        build = subprocess.run(['./build.sh'], cwd=tree, capture_output=True, text=True)
        if build.returncode != 0:
            verdict = 'build failed'
            open(os.path.join(out, 'build-%03d.log' % k), 'w').write(build.stdout[-4000:] + build.stderr[-4000:])
        else:
            test = subprocess.run(['./build/compiler', 'test-tier0'], cwd=tree, capture_output=True, text=True)
            verdict = 'killed' if test.returncode != 0 else 'survived'
            lines = [l for l in (test.stdout + test.stderr).splitlines() if 'validation' in l or 'failed' in l]
            open(os.path.join(out, 'test-%03d.log' % k), 'w').write('\n'.join(lines[:12] + lines[-3:]) + '\n')
        status.write('%d\t%s\t%s\n' % (k, verdict, name)); status.flush()
finally:
    open(path, 'w').write(clean)
    status.write('restored\n'); status.flush()
