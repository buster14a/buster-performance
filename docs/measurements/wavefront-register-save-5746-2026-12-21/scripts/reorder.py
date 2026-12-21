#!/usr/bin/env python3
# Reorder clang -S function chunks of TARGET into the function sequence of BASE (built without IPRA).
# usage: reorder.py BASE.s TARGET.s OUT.s
import re, sys
from collections import defaultdict, deque
BEGIN = re.compile(r'# -- Begin function (\S+)')
END = re.compile(r'# -- End function')

def parse(path):
    lines = open(path).read().splitlines(keepends=True)
    begins = []
    ends = []
    for i, l in enumerate(lines):
        m = BEGIN.search(l)
        if m:
            begins.append((i, m.group(1)))
        if END.search(l):
            ends.append(i)
    if len(begins) != len(ends):
        raise SystemExit(f'{path}: {len(begins)} begins, {len(ends)} ends')
    ranges = []
    for k, ((bi, name), ei) in enumerate(zip(begins, ends)):
        if ei < bi:
            raise SystemExit(f'{path}: end before begin for {name}')
        s = bi if k == 0 else ends[k - 1] + 1
        ranges.append((name, s, ei + 1))
    prefix = lines[:ranges[0][1]] if ranges else lines
    tail = lines[ends[-1] + 1:] if ends else []
    secline = []
    cur = None
    for l in lines:
        secline.append(cur)
        st = l.strip()
        if st.startswith('.section') or st in ('.text', '.data', '.bss'):
            cur = l
    chunks = []
    for name, s, e in ranges:
        chunks.append((name, ''.join(lines[s:e]), secline[s]))
    return ''.join(prefix), chunks, ''.join(tail)

def main():
    if len(sys.argv) != 4:
        raise SystemExit('usage: reorder.py BASE.s TARGET.s OUT.s')
    bprefix, bchunks, btail = parse(sys.argv[1])
    tprefix, tchunks, ttail = parse(sys.argv[2])
    bnames = [n for n, _, _ in bchunks]
    if sorted(bnames) != sorted(n for n, _, _ in tchunks):
        bn, tn = set(bnames), set(n for n, _, _ in tchunks)
        raise SystemExit(f'chunk name mismatch missing={sorted(bn-tn)[:8]} extra={sorted(tn-bn)[:8]}')
    byname = defaultdict(deque)
    for n, txt, sec in tchunks:
        byname[n].append((txt, sec))
    out = [tprefix]
    for n in bnames:
        txt, sec = byname[n].popleft()
        # Insert the chunk's starting section only when the chunk does not begin
        # with its own section directive (consecutive functions share a section).
        first = ''
        for ln in txt.splitlines():
            st = ln.strip()
            if not st or st.startswith('#'):
                continue
            first = st
            break
        if sec is not None and not (first.startswith('.section') or first in ('.text', '.data', '.bss')):
            out.append(sec)
        out.append(txt)
    out.append(ttail)
    with open(sys.argv[3], 'w') as f:
        f.write(''.join(out))

if __name__ == '__main__':
    main()
