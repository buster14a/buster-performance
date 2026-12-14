#!/bin/bash
# sweep.sh TAG NAME...: the builds NAME... (their sources in src-NAME) at eight placements, each placement's builds
# and its timing a hold of their own. Logs: sweep-TAG-pPAD.log; a summary line a build at the end of sweep-TAG.log.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
tag=$1; shift
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
for pad in 0 528 1056 1584 2112 2640 3168 3696; do
  for name in "$@"; do
    ../lock.sh "build the tape harness ($name, placement $pad)" "$clang" -march=znver5 -O3 -g -I"$W/src-$name" -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -static -DPLACEMENT_PAD=$pad "$W/tape_main.c" "$W/src-$name/buster/compiler/c_tape.c" -o "$W/bin/tape-$name-p$pad" > /dev/null 2>&1
  done
  ../lock.sh "the tape path on sqlite3.c at placement $pad: $*" ./padstat.sh $pad "$@" > sweep-$tag-p$pad.log 2>&1
  for name in "$@"; do rm -f "$W/bin/tape-$name-p$pad"; done
done
python3 - "$tag" "$@" > sweep-$tag.log <<'PY'
import re, sys, glob
tag = sys.argv[1]; names = sys.argv[2:]
data = {n: {'cycles': [], 'instructions': [], 'branch-misses': []} for n in names}
for f in sorted(glob.glob('sweep-%s-p*.log' % tag)):
    cur = None
    for l in open(f):
        m = re.match(r'== (\S+) pad (\d+) round (\d)', l)
        if m: cur = m.group(1); continue
        m = re.match(r'\s*([\d,]+)\s+(cycles|instructions|branch-misses):u', l)
        if m and cur in data: data[cur][m.group(2)].append(int(m.group(1).replace(',', '')))
for n in names:
    c = data[n]['cycles']
    if not c: print(n, 'no data'); continue
    print('%-8s cycles mean %.3f M  min %.3f  max %.3f  (%d readings)  instructions %.3f M  mispredicted %.1f K' % (n, sum(c) / len(c) / 1e6, min(c) / 1e6, max(c) / 1e6, len(c), sum(data[n]['instructions']) / len(data[n]['instructions']) / 1e6, sum(data[n]['branch-misses']) / len(data[n]['branch-misses']) / 1e3))
print('done')
PY
