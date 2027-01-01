# calib.py LIMITS_ZEN4 LIMITS_ZEN5 CYCLES_HERE CC.s SAMPLES FORMS.json MIX.py
# the eight functions of today's compiler that gave the price ratio: limits per instruction on both CPUs beside the cycles measured on both.
import re, subprocess, collections, sys
# cycles an instruction here with mispredictions, here without them at 18 cycles each, on the 9700X without them (33 each; the record's cycles by function over my counts)
fn = {'wf_lex_tile_core': (.607, .529, .311), 'wf_encode_flush': (.521, .509, .340), 'wf_warp_inactive_if': (.593, .494, .239), 'wf_intern_batch_t1s_4w': (.586, .581, .322), 'wf_intern_batch_t1_2w': (1.426, 1.401, .393), 'wf_intern_block_scan': (.450, .426, .258), 'wf_structure_tile': (.620, .618, .370), 'wf_pp_newlines_avx512': (.453, .435, .253)}
L4, L5, M4 = [float(x) for x in sys.argv[1:4]]      # the chain: limits there and here (mix.py), cycles here without mispredictions
base = {}; addr = collections.defaultdict(list); cur = None
for l in open(sys.argv[4]):
    m = re.match(r'^([0-9a-f]+) <(.+)>:', l)
    if m: cur = m[2]; base[cur] = int(m[1], 16); continue
    m = re.match(r'^ *([0-9a-f]+):\t', l)
    if m and cur in fn: addr[cur].append(int(m[1], 16))
h = collections.defaultdict(collections.Counter)
for l in open(sys.argv[5]):
    c, s = l.split(); m = re.match(r'(.+)\+0x([0-9a-f]+)$', s)
    if m and m[1] in fn: h[m[1]][base[m[1]] + int(m[2], 16)] += int(c)
print('%-24s %8s %6s %6s %6s %6s %6s %6s %6s' % ('function', 'samples', 'lim 4', 'lim 5', 'ratio', 'meas4', 'meas5', 'ratio', 'waits')); R = []
for f, (gross, net18, b) in fn.items():
    a = gross - (gross - net18) * 14 / 18
    if f not in addr: print(f, 'not in the binary'); continue
    open('f.hist', 'w').write(''.join('%x %d\n' % (x, h[f][x]) for x in addr[f]))
    o = subprocess.run([sys.executable, sys.argv[7], sys.argv[4], 'f.hist', sys.argv[6], '1'], capture_output=True, text=True).stdout
    l4, l5 = [float(x) for x in re.findall(r'limits of the loops together ([0-9.]+)', o)]; z = re.search(r'token: (\d+)% vector or mask, (\d+)%.*?vpgather ([0-9.]+).*?to memory ([0-9.]+)', o)
    print('%-24s %8d %6.3f %6.3f %6.2f %6.3f %6.3f %6.2f %6.2f   vector %s%%, 512-bit %s%%, gathers %s, compress to memory %s; the chain with these waits %.2f' % (f, sum(h[f].values()), l4, l5, l5 / l4, a, b, b / a, (b - l5) / (a - l4), *z.groups(), (L5 + (b - l5) / (a - l4) * (M4 - L4)) / M4)); R.append((f, sum(h[f].values()), a, b, (L5 + (b - l5) / (a - l4) * (M4 - L4)) / M4, l4, l5))
R7 = [r for r in R if r[0] != 'wf_intern_batch_t1_2w']
for n, S in (('all eight', R), ('without the one that waits for the name table', R7)):
    w = sum(r[1] for r in S); a = sum(r[1] * r[2] for r in S) / w; b = sum(r[1] * r[3] for r in S) / w
    print('%s: %.3f cycles an instruction here, %.3f on the 9700X, ratio %.2f' % (n, a, b, b / a))
p = sorted(r[4] for r in R7); print('the chain with the waits of each of the seven: %s; median %.2f' % (' '.join('%.2f' % x for x in p), p[3]))
