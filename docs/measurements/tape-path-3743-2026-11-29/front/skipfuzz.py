#!/usr/bin/env python3
# skipfuzz.py SEED COUNT: random skipped groups (comments, quotes, splices, directives) against clang, through oracle.py
import random, subprocess, sys, os
seed, count = int(sys.argv[1]), int(sys.argv[2])
rng = random.Random(seed)
frags = ['/*', '*/', '//', '/', '*', '"', "'", '\\', '\\\n', '#endif', '#else', '#if 1', '#ifdef X', '#elif 1', '# endif', '#define M', '#', ' ', ' ', '\t', '\n', '\n', '\n',
         'word', 'x = 1;', '"str"', "'c'", '"a\\"b"', "'\\''", '/* c */', '/**/', '/*/', '// line', 'don\'t', '\r\n', '\\\r\n', 'int v%d;', '*/ #endif', '/* a\nb */', '"/*"', "'/*'",
         '#if 0', '#elif 0', '#error it\'s /* odd', '\n#endif', '\n#endif\n', '\n#else\n', 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa', '/* ' + 'c' * 70 + ' */']
if os.environ.get('COND', '0') != '0': frags = [f for f in frags if f not in ('"', "'", 'don\'t', '#error it\'s /* odd', '\\', '#')] + ['a', 'b+=1', '->', '...', '<<=', '0x1p-3', '1.5e+3', '.5', 'L"w"', "u'c'", 'x##y']
os.makedirs('fuzz', exist_ok=True)
sys_opts = ['--predefines', '/home/user/work/front/predefines-host.h', '-isystem', '/usr/lib/llvm-23/lib/clang/23/include', '-isystem', '/usr/include/x86_64-linux-gnu', '-isystem', '/usr/include']
tally = {}
reasons = {}
for n in range(count):
    parts = ['int start;\n', ' ' * rng.randrange(0, 70), '\n#if %s\n' % os.environ.get('COND', '0')]
    k = 0
    for _ in range(rng.randrange(1, 40)):
        f = rng.choice(frags)
        if f.lstrip('\n').startswith('#') and rng.random() < 0.8: f = rng.choice(['/*', '*/', '"', "'", '//', 'w', '\n', '/* c */', '\\\n'])
        if '%d' in f: f = f % k; k += 1
        parts.append(f)
        if rng.random() < 0.3: parts.append(' ' * rng.randrange(0, 66))
    parts.append(rng.choice(['\n#endif\nint tail_a;\n', '\n#endif\nint tail_a;\n#if 0\n*/\n#endif\nint tail_b;\n', '\n#endif\nint tail_a;\n#if 0\n"\n*/\n#endif\nint tail_b;\n']))
    text = ''.join(parts)
    path = 'fuzz/%s%d_%d.c' % (os.environ.get('TAG', 's'), seed, n)
    open(path, 'w', newline='').write(text)
    extra = sys.argv[3:]
    r = subprocess.run(['python3', 'oracle.py', 'check', '--quiet'] + extra + ['--'] + sys_opts + [path], capture_output=True, text=True)
    tally[r.returncode] = tally.get(r.returncode, 0) + 1
    if r.returncode == 2:
        why = r.stdout.strip().split('bail: ')[-1][:60]
        reasons[why] = reasons.get(why, 0) + 1
    if r.returncode in (1, 4) or r.returncode > 4 or r.returncode < 0:
        print('FAIL', r.returncode, path, r.stdout.strip()[:300], r.stderr.strip()[:300])
    else:
        os.remove(path)
print(sorted(reasons.items(), key=lambda x: -x[1]))
print('seed', seed, 'tally (0 same, 2 bail, 3 both refuse):', sorted(tally.items()))
