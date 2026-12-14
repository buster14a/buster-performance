#!/usr/bin/env python3
# usage: canon.py FILELIST  -- groups units by (dir if any quoted include, canonical leading include list),
# skipping blank lines, // and /* */ comments; stops at the first other text.
import sys, os, re, collections
DEFS = len(sys.argv) > 2
def block(path):
    s = open(path, 'rb').read()
    i, n, incs, quoted = 0, len(s), [], False
    ninc = [0]
    while i < n:
        c = s[i:i+1]
        if c in (b' ', b'\t', b'\r', b'\n'):
            i += 1
        elif s.startswith(b'//', i):
            j = s.find(b'\n', i)
            if j < 0 or s[j-1:j] == b'\\': break
            i = j + 1
        elif s.startswith(b'/*', i):
            j = s.find(b'*/', i + 2)
            if j < 0: break
            i = j + 2
        elif c == b'#':
            j = s.find(b'\n', i)
            if j < 0: break
            line = s[i:j]
            m = re.match(rb'#[ \t]*include[ \t]*([<"])([^>"]*)[>"][ \t\r]*$', line)
            d = re.match(rb'#[ \t]*(define|undef)[ \t]+(.*?)[ \t\r]*$', line) if DEFS else None
            if d and (b'/*' in line or b'//' in line or line.endswith(b'\\')): d = None
            if not m and not d: break
            if m:
                incs.append((m.group(1) + m.group(2)).decode('latin1'))
                quoted = quoted or m.group(1) == b'"'
                ninc[0] += 1
            else:
                incs.append(('D' + re.sub(rb'\s+', b' ', d.group(1) + b' ' + d.group(2)).decode('latin1')))
            i = j + 1
        else:
            break
    while incs and incs[-1].startswith('D'): incs.pop()
    return (incs if ninc[0] else []), quoted
groups = collections.Counter()
none = 0
lines = [l.strip() for l in open(sys.argv[1]) if l.strip()]
for f in lines:
    incs, q = block(f)
    if not incs:
        none += 1
        continue
    key = ((os.path.dirname(f) if q else ''), tuple(incs))
    groups[key] += 1
sizes = list(groups.values())
print("units=%d no_block=%d keys=%d reuses_admit_first=%d reuses_admit_second=%d" % (len(lines), none, len(groups), sum(s - 1 for s in sizes if s >= 2), sum(s - 2 for s in sizes if s >= 3)))
for k, v in groups.most_common(8):
    print(v, k[0][-30:], k[1][:4])
