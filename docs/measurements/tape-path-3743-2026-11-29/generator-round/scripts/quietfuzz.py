#!/usr/bin/env python3
# quietfuzz.py SEED COUNT: skipped groups with long stretches that hold no '#' (comment edges, literals, splices of
# every sort in them) before lines that are or aren't directives, against clang through oracle.py. Aimed at the skip
# scan's quiet stretches: what a stretch leaves open decides whether the line after it is read.
import random, subprocess, sys, os
seed, count = int(sys.argv[1]), int(sys.argv[2])
rng = random.Random(seed)
B = chr(92)
plain = ['word ', 'x = 1;\n', 'int f(void) { return 0; }\n', 'a' * 61, '\n', '\n', ' ', 'y += 2; ', 'call(a, b);\n']
edges = ['/* c */', '/*\n** doc\n*/\n', '/* open ', ' close */', '*/', '/*', '/**/', '/*/', '*/*', '/* a */ /* b */', '\n*/\n', '/*\n', '** text\n', ' * text\n', '/* ' + 'c' * 70 + ' */', '/', '*']
lines = ['// line\n', '// has /* in it\n', '// ends in a backslash ' + B + '\n', '// */\n']
quotes = ['"str"', '"/*"', '"*/"', "'/*'", '"unterminated', "don't", '"a' + B + '"b /*"', "'" + B + "''", '"R"', 'R"x(', 'INTEGER"', 'L"w"']
splices = [B + '\n', '/' + B + '\n*', '*' + B + '\n/', '/' + B + '\n/', B + ' \n', B + '\r\n', '/' + B + '\r\n*', B + '\n' + B + '\n', '*/' + B + '\n*', '/' + B + '\n*/']
other = ['%', '%:', '% :', ':', 'R', '"']
prefixes = ['', '', '', '', ' ', '\t', '/* c */ ', '*/ ', 'x ', '/**/', B + '\n', '  ', '/* a */ /* b */ ']
directives = ['#else', '#else', '#else', '#elif 1', '# else', '#  else', '%:else', '#define Q 1', '#elif 0', '#', '#elif 1 /* x */', '#else // y']
suffixes = ['\n', '\n', '\n', ' // c\n', ' /* c */\n', ' /* open\n', ' ' + B + '\n', '\r\n']
weights = os.environ.get('MIX', 'p8e6l2q3s2o1')
mix = {'p': plain, 'e': edges, 'l': lines, 'q': quotes, 's': splices, 'o': other}
pool = []
for i in range(0, len(weights), 2):
    pool += [mix[weights[i]]] * int(weights[i + 1])
os.makedirs('fuzz', exist_ok=True)
sys_opts = ['--predefines', '/home/user/work/front/predefines-host.h', '-isystem', '/usr/lib/llvm-23/lib/clang/23/include', '-isystem', '/usr/include/x86_64-linux-gnu', '-isystem', '/usr/include']
tally = {}
reasons = {}
fails = 0
for n in range(count):
    parts = ['int start;\n', ' ' * rng.randrange(0, 70), '\n']
    k = 0
    for _ in range(rng.randrange(1, 5)):
        # A unit closes itself whatever its probe turns out to be: `#if 0`, a stretch, a line that is an #else or isn't,
        # a declaration that shows which, then a comment's end and the #endif.
        parts.append('#if 0\n')
        for _ in range(rng.randrange(0, 40)):
            parts.append(rng.choice(rng.choice(pool)))
            if rng.random() < 0.25: parts.append(' ' * rng.randrange(0, 66))
        if rng.random() < 0.85: parts.append('\n')
        parts.append(rng.choice(prefixes) + rng.choice(directives) + rng.choice(suffixes))
        parts.append('int v%d;\n' % k); k += 1
        parts.append(rng.choice(['\n*/\n#endif\n', '\n*/\n#endif\n', '\n/**/\n*/\n#endif\n', '\n*/\n#endif\n']))
        parts.append('int w%d;\n' % k); k += 1
    parts.append('int tail;\n')
    text = ''.join(parts)
    path = 'fuzz/%s%d_%d.c' % (os.environ.get('TAG', 'q'), seed, n)
    open(path, 'w', newline='').write(text)
    r = subprocess.run(['python3', 'oracle.py', 'check', '--quiet'] + sys.argv[3:] + ['--'] + sys_opts + [path], capture_output=True, text=True)
    tally[r.returncode] = tally.get(r.returncode, 0) + 1
    if r.returncode == 2:
        why = r.stdout.strip().split('bail: ')[-1][:60]
        reasons[why] = reasons.get(why, 0) + 1
    if r.returncode in (1, 4) or r.returncode > 4 or r.returncode < 0:
        fails += 1
        print('FAIL', r.returncode, path, r.stdout.strip()[:300], r.stderr.strip()[:300])
    else:
        os.remove(path)
print(sorted(reasons.items(), key=lambda x: -x[1])[:8])
print('seed', seed, 'FAILS', fails, 'tally (0 same, 2 bail, 3 both refuse):', sorted(tally.items()))
