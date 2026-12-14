#!/bin/bash
# ginstr.sh [TAG]: the generator alone on sqlite3's stream under callgrind (a build for haswell: valgrind has no
# AVX-512): its instructions in all, by source file, and the ten functions with the most. A line for a log.
cd /home/user/work/gen
tag=${1:-now}
clang -O3 -g -march=haswell -I/home/user/buster/src -fwrapv -funsigned-char -fno-strict-aliasing -w gen_main_cg.c -o gen-cg || exit 1
valgrind --tool=callgrind --callgrind-out-file=cg.out ./gen-cg sq-bench/sqlite3.i -o /dev/null > /dev/null 2>&1
callgrind_annotate cg.out 2>&1 | grep -E "^ *[0-9,]+ \(" | sed 's|/home/user/wt-gen/src/buster/compiler/||; s|/home/user/buster/src/buster/compiler/||; s| \[/home/user/work/gen/gen-cg\]||' > /tmp/claude-0/cg-all.txt
python3 - "$tag" <<'PY'
import re, collections, sys
gen = 0; byfn = collections.Counter(); byfile = collections.Counter()
for l in open('/tmp/claude-0/cg-all.txt'):
    m = re.match(r'\s*([\d,]+) \(\s*[\d.]+%\)\s+(\S+?):(\S+)', l)
    if not m: continue
    n = int(m.group(1).replace(',', '')); f = m.group(2); fn = m.group(3)
    if re.match(r'c_tape_(cc|expr|values|types|x86|elf|shapes)\.c$', f): gen += n; byfn[fn] += n; byfile[f] += n
print('%s: generator %.3f M instructions (%.1f a token); %s' % (sys.argv[1], gen / 1e6, gen / 716157, ', '.join('%s %.2f' % (f.replace('c_tape_', '').replace('.c', ''), n / 1e6) for f, n in byfile.most_common())))
print('   ' + ', '.join('%s %.2f' % (fn.replace('tape_cc_', ''), n / 1e6) for fn, n in byfn.most_common(12)))
PY
