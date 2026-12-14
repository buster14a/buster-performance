import sys, collections
def cls(k):
    if k == 1: return 'i'
    if k == 2 or k == 4: return 'k'
    if k == 27: return '>'
    if k == 26: return '.'
    if k == 32: return '='
    if 33 <= k <= 42: return '@'
    if k in (43, 44): return 'A'           # || &&
    if 45 <= k <= 47 or 54 <= k <= 60: return 'o'   # arithmetic and bit operators (unary or binary by position)
    if 48 <= k <= 53: return 'c'
    if k == 61: return '!'
    if k == 28: return '~'
    if k in (62, 63): return 'D'
    if k == 22: return ';'
    if k == 16: return '('
    if k == 17: return ')'
    if k == 23: return ','
    if k in (83, 85): return 'I'
    if k == 82: return 'J'
    if k == 18: return '{'
    if k == 19: return '}'
    if k == 20: return '['
    if k == 21: return ']'
    if k == 84: return 'Z'
    return 'X%d' % k
lines = open(sys.argv[1]).read().split('\n')
units = []
i = 0
while i + 2 < len(lines):
    h = lines[i].split(' ', 6)
    if len(h) == 7 and lines[i + 1].startswith(' T') and lines[i + 2].startswith(' M'):
        kinds = [int(t.split(':')[0]) for t in lines[i + 1][3:].split()]
        units.append((h[0], int(h[1]), ''.join(cls(k) for k in kinds), h[6]))
        i += 3
    else:
        i += 1
tot = sum(u[1] for u in units)
cyc = collections.Counter(); cnt = collections.Counter(); ex = {}
for c, t, s, e in units:
    cyc[s] += t; cnt[s] += 1; ex.setdefault(s, e)
print("units %d; distinct structural signatures %d" % (len(units), len(cyc)))
for N in (16, 32, 64, 128, 256, 512, 1024, 2048):
    print("top %4d signatures: %.1f%% of cycles, %.1f%% of units" % (N, 100 * sum(c for _, c in cyc.most_common(N)) / tot, 100 * sum(cnt[k] for k, _ in cyc.most_common(N)) / len(units)))
# restricted: flat (no parens except if/call wrappers) signatures only
import re
flat = re.compile(r'^(?:I\(|J)?[!~]?[ik](?:[>.]i)*(?:[=@oc][!~]?[ik](?:[>.]i)*){0,3}(?:\)\{?|;)$')
call = re.compile(r'^(?:[ik](?:[>.]i)*=)?i\((?:o?[ik](?:[>.]i)*(?:,o?[ik](?:[>.]i)*)*)?\);$')
fc = sum(t for c, t, s, e in units if flat.match(s)); fn = len(set(s for c, t, s, e in units if flat.match(s)))
cc = sum(t for c, t, s, e in units if call.match(s)); cn = len(set(s for c, t, s, e in units if call.match(s)))
print("flat non-call units (<=4 operands with member chains): %.1f%% of cycles in %d signatures" % (100 * fc / tot, fn))
print("call units with flat arguments: %.1f%% of cycles in %d signatures" % (100 * cc / tot, cn))
for N, (s, c) in enumerate(cyc.most_common(45)):
    print("%3d %5.2f%% x%-5d %-30s %s" % (N + 1, 100 * c / tot, cnt[s], s[:30], ex[s]))
