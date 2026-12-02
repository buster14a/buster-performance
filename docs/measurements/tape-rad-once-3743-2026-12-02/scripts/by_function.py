import re, sys, collections, subprocess
# Usage: by_function.py ANNOTATE FRONT_C BASE_C : the annotate's sorted summary (file:line percents) by enclosing function
ann, front, base = sys.argv[1], sys.argv[2], sys.argv[3]
src = {'c_tape_front.c': open(front).read().split('\n'), 'c_tape_base.c': open(base).read().split('\n')}
def enclosing(f, n):
    L = src.get(f)
    if L is None or n <= 0: return f + ':?'
    for i in range(min(n, len(L)) - 1, -1, -1):
        m = re.match(r'^(?:static |)(?:inline |)(?:__attribute__\(\([^)]*\)\) )*(?:static |inline )*[\w\s\*]+?\b(\w+)\(', L[i])
        if m and not L[i].startswith(' ') and not L[i].startswith('//') and not L[i].startswith('#'):
            return m.group(1)
    return f + ':?'
tot = collections.Counter(); lines = collections.defaultdict(list)
for line in open(ann):
    m = re.match(r'\s+([\d.]+) (c_tape_\w+\.c):(\d+)$', line)
    if m:
        p, f, n = float(m.group(1)), m.group(2), int(m.group(3))
        fn = enclosing(f, n) if n else f + ':0'
        tot[fn] += p; lines[fn].append((n, p))
    elif line.startswith(' Percent'):
        break
for fn, p in tot.most_common(25):
    top = sorted(lines[fn], key=lambda x: -x[1])[:5]
    print('%6.2f  %-32s %s' % (p, fn, ' '.join('%d:%.1f' % t for t in top)))
