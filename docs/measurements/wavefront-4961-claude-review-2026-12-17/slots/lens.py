import subprocess, sys, collections
obj = sys.argv[1]
out = subprocess.run(['objdump', '-d', '-w', '--no-addresses' if False else '-d', obj], capture_output=True, text=True).stdout
hist = collections.Counter()
n = 0; tot = 0
for line in out.splitlines():
    parts = line.split('\t')
    if len(parts) >= 3 and parts[0].strip().endswith(':'):
        b = parts[1].split()
        L = len(b)
        if L == 0: continue
        hist[L] += 1; n += 1; tot += L
print(obj, 'insns', n, 'bytes', tot, 'avg %.2f' % (tot / n))
over = sum(c for L, c in hist.items() if L > 8)
slot = sum(c * (8 if L <= 8 else 16) for L, c in hist.items())
print('  >8 bytes: %d (%.2f%%)  fixed 8-byte slots: %d bytes (%.2fx)' % (over, 100.0 * over / n, slot, slot / tot))
print('  ', ' '.join('%d:%d' % (L, hist[L]) for L in sorted(hist)))
