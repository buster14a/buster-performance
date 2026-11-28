import sys, re, collections
# Sum an annotation's instruction percentages by the source line printed before them.
for path in sys.argv[1:]:
    acc = collections.Counter(); cur = '?'; total = 0.0; samples = ''
    for line in open(path, errors='replace'):
        m = re.match(r'\s*Percent.*\((\d+) samples', line)
        if m: samples = m.group(1)
        m = re.match(r'\s+:\s+\d+\s+(.*\S)', line)
        if m and not re.match(r'\s+:\s+[0-9a-f]+:', line):
            cur = m.group(1)[:110]; continue
        m = re.match(r'\s+(\d+\.\d+)\s+:\s+[0-9a-f]+:', line)
        if m:
            p = float(m.group(1)); acc[cur] += p; total += p
    print('==', path.split('/')[-1], samples, 'samples')
    for k, v in acc.most_common(int(sys.argv[0] and 28)):
        print('%6.2f  %s' % (v, k))
