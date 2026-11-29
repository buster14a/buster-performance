#!/bin/bash
# sample.sh [front args]: a sampled profile of the front on sqlite3.c, by function and by source line
cd /home/user/wt-front && clang -O3 -g -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wextra -no-pie -static /home/user/work/front/front_main.c -o /home/user/work/front/front-static || exit 1
cd /home/user/work/front && FRONT=./front-static ./sq.sh --repeat ${REPEAT:-150} --sample samples.txt "$@" > /dev/null 2>&1
total=$(wc -l < samples.txt)
echo "samples $total"
addr2line -f -i -e front-static < samples.txt > samples.sym 2>/dev/null
# by function: the outermost (non-inlined) frame is the last function name printed for an address; -i prints inlined frames first.
python3 - "$total" <<'PY'
import sys, collections, subprocess
total = int(sys.argv[1])
addrs = [l.strip() for l in open('samples.txt')]
out = subprocess.run(['addr2line', '-f', '-e', 'front-static'], input='\n'.join(addrs), capture_output=True, text=True).stdout.split('\n')
funcs = collections.Counter(); lines = collections.Counter()
for i in range(0, len(out) - 1, 2):
    funcs[out[i]] += 1
    lines[out[i + 1].split('/')[-1].split(' ')[0]] += 1
print('-- by function (the innermost inlined)')
for f, c in funcs.most_common(22): print('%6.2f%% %s' % (100.0 * c / total, f))
print('-- by line')
for f, c in lines.most_common(45): print('%6.2f%% %s' % (100.0 * c / total, f))
PY
