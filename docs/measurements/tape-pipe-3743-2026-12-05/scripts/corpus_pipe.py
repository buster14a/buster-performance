#!/usr/bin/env python3
# corpus_pipe.py COMPILER LIST [JOBS]: each unit of LIST (lines "path<TAB>options") compiled by --tape and by --tape-pipe;
# status, stderr, the reason for leaving and the object must be the same.
import sys, os, subprocess, hashlib, concurrent.futures, tempfile, shlex
compiler, listing = sys.argv[1], sys.argv[2]
jobs = int(sys.argv[3]) if len(sys.argv) > 3 else 2
units = [l.rstrip('\n').split('\t') for l in open(listing) if l.strip()]
def one(args):
    index, (path, options) = args
    out = []
    with tempfile.TemporaryDirectory(dir=os.environ.get('WORK', '/tmp')) as d:
        for mode in ('--tape', '--tape-pipe'):
            obj = os.path.join(d, 'a.o'); bails = os.path.join(d, 'bails.txt')
            for f in (obj, bails):
                if os.path.exists(f): os.unlink(f)
            env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
            try:
                r = subprocess.run([compiler, '-c', mode, '-w'] + shlex.split(options) + [path, '-o', obj], cwd=os.path.dirname(path), env=env, capture_output=True, timeout=120)
                rc, err = r.returncode, r.stderr
            except subprocess.TimeoutExpired:
                rc, err = 'timeout', b''
            data = open(obj, 'rb').read() if os.path.exists(obj) else None
            sha = (hashlib.sha256(data).hexdigest(), b'buster tape' in data) if data is not None else None
            why = open(bails).read() if os.path.exists(bails) else 'MISSING'
            out.append((rc, sha, hashlib.sha256(err).hexdigest(), why))
    return index, path, out
same = differ = taped = written = 0
with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
    for index, path, (a, b) in pool.map(one, enumerate(units)):
        if a == b: same += 1
        else:
            differ += 1
            print('DIFFER', path, a, b, flush=True)
        written += a[0] == 0
        taped += a[0] == 0 and a[1] is not None and a[1][1]
print(f'{len(units)} units: {same} the same, {differ} differ; {written} compiled, {taped} of them by the tape path')
