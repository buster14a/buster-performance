#!/bin/bash
# The units' preludes alone (each file to its last #include line): what a unit costs before its own code.
D=~/buster-fast-bench/3743-opencode-gbs
cd $D; mkdir -p results
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research on main 86ddcaf3b" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
while [ ! -f results/q3.done ]; do sleep 5; done
python3 - <<'PY'
import os, re
for name in ('lua', 'muslw'):
    out = []; kept = 0; dropped = 0
    for line in open('lists/%s.list' % name):
        f = line.rstrip('\n').split('\t')
        i = max(k for k, a in enumerate(f) if a.endswith('.c') and k > 0 and f[k - 1] != '-o')
        src = f[i]
        text = open(src, 'rb').read().split(b'\n')
        last = max((k for k, l in enumerate(text) if re.match(rb'\s*#\s*include\b', l)), default=-1)
        prelude = text[:last + 1]
        depth = 0
        for l in prelude:
            if re.match(rb'\s*#\s*if', l): depth += 1
            elif re.match(rb'\s*#\s*endif', l): depth -= 1
        if depth != 0 or any(b'/*' in l and b'*/' not in l for l in prelude[-1:]): dropped += 1; continue
        # the prelude's own text may hold declarations between includes; they stay: the cut is where the last include ends
        d = os.path.dirname(src)
        p = os.path.join(d, '.prelude-opencode-' + os.path.basename(src))
        p = '/dev/shm/opencode-gbs/prelude/%s/%s' % (name, src.replace('/', '_'))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, 'wb').write(b'\n'.join(prelude) + b'\n')
        f[i] = p
        f.insert(1, '-I' + d)
        out.append('\t'.join(f) + '\n'); kept += 1
    open('lists/%s-prelude.list' % name, 'w').write(''.join(out))
    print(name, 'preludes', kept, 'dropped', dropped)
PY
$X ./stat.sh lua-prelude 20 bails > results/stat-lua-prelude.txt 2>&1
$X ./stat.sh muslw-prelude 5 bails > results/stat-muslw-prelude.txt 2>&1
for l in lua-prelude muslw-prelude; do $X python3 tokens.py lists/$l.list $D/buster/build/compiler; done > results/tokens-prelude.txt 2>&1
echo Q4-DONE > results/q4.done
