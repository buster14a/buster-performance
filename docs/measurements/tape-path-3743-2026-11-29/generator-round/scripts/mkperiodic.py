#!/usr/bin/env python3
# mkperiodic.py SOURCE FROM TO COPIES OUT: SOURCE (preprocessed C), then COPIES copies of the function definitions
# whose lines lie in FROM..TO, each copy's functions renamed with the copy's number. For timing a compiler on text it
# has seen before: the same statements in the same order, over and over.
import re, sys
src, a, b, copies, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
lines = open(src).read().split('\n')
funcs = []
i = a
while i < b:
    if lines[i] == '}':
        # walk back to the header: a line at column 0 that ends in '{'
        j = i - 1
        while j > a and not (lines[j].endswith('{') and lines[j][:1] not in (' ', '\t', '}', '')):
            j -= 1
        k = j
        while k > a and lines[k - 1].strip() != '' and not lines[k - 1].rstrip().endswith((';', '}')) and lines[k - 1][:1] != '#':
            k -= 1
        head = ' '.join(lines[k:j + 1])
        head = re.sub(r'__attribute__\s*\(\(.*?\)\)', ' ', head)
        m = re.search(r'([A-Za-z_]\w*)\s*\(', head)
        if m and j > a and not head.lstrip().startswith(('typedef', 'struct', 'union', 'enum')) and '=' not in head.split('(')[0]:
            funcs.append((k, i, m.group(1)))
    i += 1
# keep functions that don't overlap
kept = []
last = -1
for k, i, name in funcs:
    if k > last:
        kept.append((k, i, name)); last = i
names = sorted({n for _, _, n in kept}, key=len, reverse=True)
protos = []
for k, i, _ in kept:
    j = k
    while not lines[j].endswith('{'):
        j += 1
    protos.append(' '.join(lines[k:j + 1])[:-1] + ';')
body = '\n'.join(protos) + '\n' + '\n'.join('\n'.join(lines[k:i + 1]) for k, i, _ in kept)
pat = re.compile(r'\b(' + '|'.join(map(re.escape, names)) + r')\b')
with open(out, 'w') as f:
    f.write('\n'.join(lines))
    f.write('\n')
    for c in range(copies):
        f.write(pat.sub(lambda m: '%s__%d' % (m.group(1), c), body))
        f.write('\n')
tokens = len(re.findall(r'[A-Za-z_]\w*|\d[\w.]*|"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)*\'|\S', body))
print('%d functions, about %d tokens a copy, %d copies, %d bytes a copy' % (len(kept), tokens, copies, len(body)))
