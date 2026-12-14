#!/usr/bin/env python3
# lines.py FILE: the oracle on each use line of FILE on its own: the lines up to the first one that is no directive
# are the definitions; each later line that is a use goes in a file of its own after them and the directives before it.
import subprocess, sys, os
src = open(sys.argv[1]).read().split('\n')
first = next(i for i, l in enumerate(src) if l.strip() and not l.lstrip().startswith('#'))
head = src[:first]; uses = []; pending = []
for l in src[first:]:
    if l.lstrip().startswith('#'): pending.append(l)
    elif l.strip(): uses.append(list(pending) + [l])
os.makedirs('fuzz', exist_ok=True)
tally = {}
census = os.environ.get('CENSUS')
for n, use in enumerate(uses):
    path = 'fuzz/line_%d.c' % n
    # each use three times, so that a plan made at the first is used at the others
    open(path, 'w').write('\n'.join(head + use + use[-1:] + use[-1:] + ['int tail_of_line;']) + '\n')
    r = subprocess.run(['python3', 'oracle.py', 'check', '--quiet', '--', path], capture_output=True, text=True)
    tally[r.returncode] = tally.get(r.returncode, 0) + 1
    extra = ''
    if census:
        c = subprocess.run(['./front-census', '--summary', path], capture_output=True, text=True).stderr
        extra = ' '.join(l.split()[1] + '=' + l.split()[2] for l in c.splitlines() if l.startswith('count plan'))
    print(r.returncode, use[-1][:70], extra, (r.stdout.strip()[:200] if r.returncode in (1, 4) else ''))
print('tally (0 same, 2 bail, 3 both refuse):', sorted(tally.items()))
