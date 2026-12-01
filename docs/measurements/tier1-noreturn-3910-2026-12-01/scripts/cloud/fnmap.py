import sys, re, subprocess, bisect, collections
# fnmap.py BINARY FUNCTIONS.txt: callgrind_annotate's per-function counts of BINARY (a PIE valgrind loads at 0x108000,
# whose symbols it doesn't read: '???:0xADDR' entries, each a called address) by the BINARY's own function symbols.
binary, path = sys.argv[1], sys.argv[2]
syms = []
for line in subprocess.run(['nm', '-S', '--defined-only', binary], capture_output=True, text=True).stdout.splitlines():
    p = line.split()
    if len(p) == 4 and p[2] in 'tTwW':
        syms.append((int(p[0], 16), int(p[1], 16), p[3]))
syms.sort(); starts = [s[0] for s in syms]
counts = collections.Counter()
for line in open(path):
    m = re.match(r'\s*([\d,]+) \([^)]*\)\s+(.*)$', line)
    if not m or 'PROGRAM TOTALS' in line: continue
    n = int(m.group(1).replace(',', '')); name = m.group(2)
    a = re.match(r"\?\?\?:0x([0-9a-f]+)", name)
    if a:
        addr = int(a.group(1), 16) - 0x108000
        i = bisect.bisect_right(starts, addr) - 1
        name = syms[i][2] if i >= 0 and addr < syms[i][0] + max(syms[i][1], 1) else 'binary:0x%x' % addr
    else:
        name = 'lib:' + name.split(':')[-1]
    counts[name] += n
for name, n in counts.most_common():
    print(n, name)
