#!/usr/bin/env python3
# Per function in an assembly listing: vzerouppers and the instructions naming ymm0-15/zmm0-15.
import re, sys, collections
path = sys.argv[1]
show = sys.argv[2:] 
low = re.compile(r'\b[yz]mm([0-9]|1[0-5])\b')
func = None
vz = collections.Counter(); dirty = collections.defaultdict(list)
for line in open(path):
    s = line.strip()
    m = re.match(r'^([A-Za-z_.$][\w.$]*):$', s)
    if m and not s.startswith('.L'):
        func = m.group(1); continue
    if s.startswith('vzeroupper'):
        vz[func] += 1
    elif low.search(s) and not s.startswith('.') :
        dirty[func].append(s)
names = sorted(set(vz) | set(dirty), key=lambda f: -vz[f])
for f in names:
    print(f"{vz[f]:5d} vzeroupper {len(dirty[f]):4d} low-wide  {f}")
    if f in show or 'all' in show:
        for d in collections.Counter(dirty[f]).most_common(40):
            print("        ", d[1], d[0])
