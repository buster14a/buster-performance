#!/usr/bin/env python3
# deffuzz.py SEED COUNT: random #define lines (names, bodies, comments, white space) and their uses against clang
import random, subprocess, sys, os
seed, count = int(sys.argv[1]), int(sys.argv[2])
rng = random.Random(seed)
bodies = ['', '0', '1', '42', '0x10', '077', '1u', '100000000000', '1.5', '.5', '1e3', 'X', 'other', 'N0', 'int', '(1)', '-1', '"s"', "'c'", 'a b', '1 2', 'X(1)', 'defined', '__LINE__', '08', '0b1', '1.', '1e+3', 'x##y', '#', 'L"w"', 'u8', '$d', '1_000', "1'000", '0xFFFFFFFFFFFFFFFF', '4294967296', '2147483648']
blanks = [' ', '  ', '\t', ' \t ', '\f', '\v', '']
tails = ['', ' ', '\t', ' /* c */', '/* c */', ' /* c */ ', ' // line', '// line', ' /* a */ /* b */', ' /* ' + 'c' * 70 + ' */', ' /* a\n b */', ' /* a \\\n b */', ' \\\n', ' /* c */ x', ' /**/', ' /* * / */', ' /*/ */', ' // c \\\n more', '\r', ' /* c *\\\n/']
os.makedirs('fuzz', exist_ok=True)
sys_opts = ['--predefines', '/home/user/work/front/predefines-host.h', '-isystem', '/usr/lib/llvm-23/lib/clang/23/include', '-isystem', '/usr/include/x86_64-linux-gnu', '-isystem', '/usr/include']
tally = {}; reasons = {}
for n in range(count):
    lines = []
    k = rng.randrange(1, 6)
    for i in range(k):
        name = 'N%d' % i
        sep = rng.choice(blanks[:4]) if rng.random() < 0.9 else rng.choice(blanks)
        body = rng.choice(bodies)
        gap = rng.choice(blanks[:4]) if body else ''
        lines.append(rng.choice(['#define', '# define', '#\tdefine', '  #define']) + sep + name + (gap + body if body else '') + rng.choice(tails) + '\n')
    for i in range(k):
        lines.append('int v%d = N%d + 0;\n' % (i, i))
    lines.append('const char* s = "end";\n')
    path = 'fuzz/d%d_%d.c' % (seed, n)
    open(path, 'w', newline='').write(''.join(lines))
    r = subprocess.run(['python3', 'oracle.py', 'check', '--quiet', '--'] + sys_opts + [path], capture_output=True, text=True)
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
