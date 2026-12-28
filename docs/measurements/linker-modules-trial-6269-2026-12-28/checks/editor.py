# editor.py TREE: every entry of the editor's database, parsed as written, and every header of the base, the linker and the tests by itself
import concurrent.futures as cf
import glob
import json
import os
import subprocess
import sys

tree = sys.argv[1]
os.chdir(tree)
d = json.load(open(glob.glob('build/cmake/*/editor.json')[0]))


def parse(arguments, what):
    p = subprocess.run(arguments, capture_output=True, text=True)
    return what, p.returncode, p.stderr


jobs = [([a for a in e['arguments'] if a != '-c'] + ['-fsyntax-only'], e['file']) for e in d]
base = [a for a in d[0]['arguments'] if a != '-c'][:-2]
for h in sorted(glob.glob('src/buster/*.h') + glob.glob('src/buster/linker/*.h') + glob.glob('src/tests/*.h') + glob.glob('src/tests/linker/*.h')):
    jobs.append((base + ['-fsyntax-only', '-Wno-unused-function', '-Wno-pragma-once-outside-header', '-x', 'c', h], h))
bad = 0
with cf.ThreadPoolExecutor(4) as pool:
    for what, status, errors in pool.map(lambda j: parse(*j), jobs):
        if status:
            bad += 1
            print(what, errors.split('\n')[0][:200])
print(len(d), 'files,', len(jobs) - len(d), 'headers,', bad, 'with errors')
