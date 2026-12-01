import sys, re, bisect
sys.path.insert(0,'/home/user/work/bin')
from dump import load
# marks.py DUMP: the rest (r1) and eager (r2) marks, by block
f = load(sys.argv[1]); B = f['blocks']
starts = sorted((b['start'], k) for k, b in B.items()); bs = [s for s, _ in starts]
def block_of(p): return starts[bisect.bisect_right(bs, p) - 1][1]
for line in open(sys.argv[1]):
    if line.startswith('V '):
        v = line.split()[1]
        for m in re.finditer(r'I(\d+)\[(\d+),(\d+)\)<r([12]),', line):
            print(v, 'I' + m.group(1), 'block', block_of(int(m.group(2))), 'rest' if m.group(4) == '1' else 'eager')
