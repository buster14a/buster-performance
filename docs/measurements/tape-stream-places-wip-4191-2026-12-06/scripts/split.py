# split.py FILE OUTDIR: one unit per function (lines starting with a type and containing "(" and "{"), sharing the prelude
import sys, os, re
src = open(sys.argv[1]).read().split('\n')
out = sys.argv[2]
os.makedirs(out, exist_ok=True)
prelude = []
n = 0
for line in src:
    m = re.match(r'^[a-z].*?\b([a-z]+[0-9]+)\(.*\{.*\}\s*$', line)
    if m:
        open(os.path.join(out, m.group(1) + '.c'), 'w').write('\n'.join(prelude) + '\n' + line + '\n')
        n += 1
    else:
        prelude.append(line)
print(n, 'units')
