# attribute.py BIN ON OFF: the histograms' instructions by innermost inlined function and by function:line, on against off.
import subprocess, sys
from collections import Counter
binary, on_path, off_path = sys.argv[1:4]
def load(p):
    c = Counter()
    for l in open(p):
        if l.startswith('rip '):
            _, a, n = l.split()
            c[int(a, 16)] += int(n)
    return c
on = load(on_path); off = load(off_path)
addrs = sorted(set(on) | set(off))
out = subprocess.run(['llvm-symbolizer', '--obj=' + binary, '--inlines', '--functions=linkage', '--output-style=LLVM'],
                     input='\n'.join('0x%x' % a for a in addrs) + '\n', capture_output=True, text=True).stdout
blocks = out.strip('\n').split('\n\n')
fn = {}; line = {}
for a, b in zip(addrs, blocks):
    rows = b.split('\n')
    name = rows[0]; loc = rows[1] if len(rows) > 1 else '?'
    fn[a] = name
    line[a] = name + ' ' + loc.split('/')[-1].rsplit(':', 1)[0]
def agg(key):
    c_on = Counter(); c_off = Counter()
    for a, n in on.items(): c_on[key[a]] += n
    for a, n in off.items(): c_off[key[a]] += n
    return c_on, c_off
for title, key in (('by function', fn), ('by line', line)):
    c_on, c_off = agg(key)
    d = sorted(((c_on[k] - c_off[k]), k) for k in set(c_on) | set(c_off))
    print('==', title, 'on %d off %d' % (sum(on.values()), sum(off.values())))
    for x, k in d[-15:][::-1]: print('%+10d %s (off %d)' % (x, k, c_off[k]))
    for x, k in d[:5]: print('%+10d %s (off %d)' % (x, k, c_off[k]))
