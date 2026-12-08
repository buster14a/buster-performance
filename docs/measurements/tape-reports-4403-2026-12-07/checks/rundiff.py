#!/usr/bin/env python3
# Each unit of a list by the default command and by --no-tape: standard error, the status, and who wrote the object.
import subprocess, sys, os, concurrent.futures
lst, compiler, out = sys.argv[1:4]
os.makedirs(out + '/t', exist_ok=True); os.makedirs(out + '/n', exist_ok=True)
def one(line):
    f = line.rstrip('\n').split('\t'); args = f[1:]
    o = args.index('-o'); name = args[o + 1]
    res = {}
    for tag, extra in (('t', []), ('n', ['--no-tape'])):
        a = list(args); a[o + 1] = '%s/%s/%s' % (out, tag, name)
        env = dict(os.environ)
        bails = '%s/%s/%s.bails' % (out, tag, name)
        if os.path.exists(bails): os.remove(bails)
        env['BUSTER_TEST_TAPE_BAILS'] = bails
        r = subprocess.run([compiler] + extra + a, cwd=out + '/' + tag, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
        reason = open(bails).read().split('\t')[0] if os.path.exists(bails) else ''
        res[tag] = (r.returncode, r.stderr, reason)
    src = [x for x in args if x.endswith('.c')][-1]
    return src, res
lines = open(lst).readlines()
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.environ.get('CORES', '4'))) as ex:
    results = list(ex.map(one, lines))
diff = said = left = 0; reasons = {}
for src, res in results:
    t, n = res['t'], res['n']
    if t[0] != n[0] or t[1] != n[1]:
        diff += 1
        if diff <= 5: print('DIFF', src, t[0], n[0]); sys.stdout.write(t[1].decode(errors='replace')[:600]); print('--- full pipeline'); sys.stdout.write(n[1].decode(errors='replace')[:600])
    if t[2]: left += 1; reasons[t[2]] = reasons.get(t[2], 0) + 1
    elif t[1]: said += 1
print('units', len(results), 'differences', diff, 'left', left, 'said by the path', said)
for k, v in sorted(reasons.items(), key=lambda x: -x[1])[:12]: print('  %5d %s' % (v, k))
