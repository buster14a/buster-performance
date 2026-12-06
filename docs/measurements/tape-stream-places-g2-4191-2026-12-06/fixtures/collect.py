# collect.py PROBE... : print, for each probe, its prelude and function lines renamed apart (tag and global suffixes)
import sys, re, os
out = []
for path in sys.argv[1:]:
    tag = os.path.basename(path)[:-2]
    pre, funcs = [], []
    for line in open(path).read().split('\n'):
        m = re.match(r'^[a-z].*?\b([a-z]+[0-9]+)\(.*\{.*\}\s*$', line)
        (funcs if m else pre).append(line)
    names = set()
    for line in pre:
        for m in re.finditer(r'\b(?:struct|union)\s+([A-Za-z_]\w*)', line):
            names.add(m.group(1))
        m = re.match(r'^(?:extern\s+)?(?:__attribute__\(\(\w+\)\)\s*)?(?:extern\s+)?[\w\s\*]+?\**\b([A-Za-z_]\w*)\s*(?:\[|\(|;)', line)
        if m and not line.startswith(('struct', 'union')) or (m and line.rstrip().endswith(';') and '{' not in line):
            names.add(m.group(1))
    for line in funcs:
        names.add(re.match(r'^[a-z].*?\b([a-z]+[0-9]+)\(', line).group(1))
    names -= {'int','long','char','short','unsigned','void','extern','const','volatile'}
    def ren(s):
        return re.sub(r'(?<!\.)(?<!->)\b(' + '|'.join(sorted(names, key=len, reverse=True)) + r')\b', lambda m: m.group(1) + '_' + tag, s) if names else s
    print('// ' + tag)
    def ren_pre(l):
        if '{' in l and re.match(r'^\s*(struct|union)', l):
            return re.sub(r'\b(struct|union)\s+([A-Za-z_]\w*)', lambda m: m.group(1) + ' ' + m.group(2) + '_' + tag, l)
        return ren(l)
    print('\n'.join(ren_pre(l) for l in pre if l.strip()))
    print('\n'.join(ren(l) for l in funcs))
