import subprocess, sys, os, concurrent.futures
lst, compiler, out = sys.argv[1:4]
os.makedirs(out + '/w', exist_ok=True)
def one(line):
    f = line.rstrip('\n').split('\t'); args = f[1:]
    o = args.index('-o'); name = args[o + 1]
    t = '%s/t/%s' % (out, name)
    if not os.path.exists(t) or b'buster tape' not in open(t, 'rb').read(): return None
    a = ['-w'] + list(args); a[o + 2] = '%s/w/%s' % (out, name)
    r = subprocess.run([compiler] + a, cwd=out + '/w', stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return name, r.returncode == 0 and open(t, 'rb').read() == open(a[o + 2], 'rb').read()
with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
    res = [r for r in ex.map(one, open(lst).readlines()) if r]
print('tape objects', len(res), 'equal to -w', sum(1 for r in res if r[1]), [r[0] for r in res if not r[1]][:5])
