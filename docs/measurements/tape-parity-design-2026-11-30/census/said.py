#!/usr/bin/env python3
# What the full pipeline says about the units the tape path writes: said.py CENSUS.tsv WORK > said.tsv
# For each unit the tape path wrote where the full pipeline printed something or failed, one line:
#   FILE  rejected|warned  the first error (quoted names as 'X'), or the warning flags, comma separated
import hashlib, re, sys
census, work = sys.argv[1], sys.argv[2]
for line in open(census):
    p = line.rstrip('\n').split('\t')
    name, status, printed, wrote = p[0], int(p[1]), int(p[2]), int(p[7])
    if not wrote or (status == 0 and printed == 0):
        continue
    key = hashlib.md5(name.encode()).hexdigest()[:16]
    text = open(f'{work}/{key}/full.txt', errors='replace').read()
    if status != 0:
        m = re.search(r' error: (.*)', text)
        said = re.sub(r"'[^']*'", "'X'", m.group(1) if m else text[:80].replace('\n', ' '))
        print(f'{name}\trejected\t{said}')
    else:
        flags = sorted(set(re.findall(r'\[(-W[a-z0-9+#=-]+)\]', text)))
        if not flags:
            m = re.search(r'warning: (.*)', text)
            flags = ['(no flag) ' + (m.group(1) if m else text[:60].replace('\n', ' '))]
        print(f'{name}\twarned\t{",".join(flags)}')
