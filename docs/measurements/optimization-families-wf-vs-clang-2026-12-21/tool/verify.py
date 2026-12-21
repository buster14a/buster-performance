#!/usr/bin/env python3
"""verify.py STUDY_DIR [--jobs N]: run every built configuration's programs once in this container and compare outputs.

speedtest1's --verify hash, Lua's five outputs, radbin's output file, the array loops' digests and Track 2's checks,
each against clang -O2's. Prints one line per configuration and writes STUDY_DIR/verify.tsv.
"""
import concurrent.futures as cf
import hashlib
import os
import shutil
import subprocess
import sys

ST_ARGS = '--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify'.split()
ST_HASH = 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739'
SCRIPTS = ['arithmetic', 'calls', 'closures', 'strings', 'tables']
LUA_DIR = '/home/user/buster/tests/wavefront/lua'


def sh(cmd, env=None, timeout=600):
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, env=env, timeout=timeout)
    return p.returncode, p.stdout


def one(root, name):
    b = '%s/bin/%s' % (root, name)
    w = '/dev/shm/v/%s' % name
    shutil.rmtree(w, ignore_errors=True)
    os.makedirs(w + '/home')
    r = {}
    rc, out = sh([b + '/speedtest1'] + ST_ARGS + [w + '/t.db'])
    r['st'] = 'ok' if rc == 0 and ST_HASH.encode() in out else 'FAIL rc=%d' % rc
    h = hashlib.sha256()
    ok = True
    for s in SCRIPTS:
        rc, out = sh([b + '/lua', '%s/%s.lua' % (LUA_DIR, s)])
        ok = ok and rc == 0
        h.update(out)
    r['lua'] = h.hexdigest()[:16] if ok else 'FAIL'
    env = dict(os.environ, HOME=w + '/home')
    rc, out = sh([b + '/radbin', '--rdi', root + '/rad/raddbg_c0g', '--out:' + w + '/o.rdi', '--thread_count:1'], env=env)
    try:
        r['rad'] = hashlib.sha256(open(w + '/o.rdi', 'rb').read()).hexdigest()[:16] if rc == 0 else 'FAIL rc=%d' % rc
    except OSError:
        r['rad'] = 'FAIL nofile'
    rc, out = sh([b + '/al', 'check'])
    r['al'] = hashlib.sha256(out).hexdigest()[:16] if rc == 0 else 'FAIL rc=%d' % rc
    rc, out = sh([b + '/t2', 'check'])
    r['t2'] = out.decode().strip().split('\n')[-1].replace('track2_check ', '') if rc == 0 else 'FAIL rc=%d' % rc
    shutil.rmtree(w, ignore_errors=True)
    return name, r


def main():
    root = sys.argv[1]
    jobs = int(sys.argv[3]) if len(sys.argv) > 3 else 4
    names = sorted(n for n in os.listdir(root + '/bin') if os.path.exists('%s/bin/%s/speedtest1' % (root, n)))
    with cf.ThreadPoolExecutor(max_workers=jobs) as pool, open(root + '/verify.tsv', 'w') as f:
        f.write('config\tspeedtest1\tlua\tradbin\tarray_loops\ttrack2\n')
        for name, r in pool.map(lambda n: one(root, n), names):
            line = '\t'.join([name, r['st'], r['lua'], r['rad'], r['al'], r['t2']])
            f.write(line + '\n')
            print(line, flush=True)


main()
