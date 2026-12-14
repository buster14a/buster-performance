# repeated-lines.py SQLITE3_C: how many of the file's code lines (comments out, directives' lines left out) are an
# earlier line token for token, and how many tokens they hold: what a memo of whole lines could reuse at best.
import re, collections, sys
src = open(sys.argv[1], 'rb').read().decode('latin-1')
out = []; pos = 0
pat = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
for m in pat.finditer(src):
    out.append(src[pos:m.start()])
    t = m.group(0)
    out.append(' ' + '\n' * t.count('\n') if t.startswith('/*') or t.startswith('//') else t)
    pos = m.end()
out.append(src[pos:])
tok = re.compile(r'[A-Za-z_]\w*|\d[\w.]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|->|\+\+|--|<<=|>>=|[-+*/%&|^!=<>]=|&&|\|\||<<|>>|\S')
lines = [l.strip() for l in ''.join(out).split('\n')]
lines = [l for l in lines if l and not l.startswith('#')]
seen = collections.Counter(); dup_lines = 0; dup_toks = 0; tot_toks = 0
by = collections.Counter(); byd = collections.Counter()
for l in lines:
    ts = tok.findall(l); key = ' '.join(ts); tot_toks += len(ts); b = min(len(ts), 20); by[b] += len(ts)
    if seen[key]: dup_lines += 1; dup_toks += len(ts); byd[b] += len(ts)
    seen[key] += 1
print('code lines %d, tokens %d' % (len(lines), tot_toks))
print('lines seen before: %d (%.1f%%), their tokens %d (%.1f%%)' % (dup_lines, 100.0 * dup_lines / len(lines), dup_toks, 100.0 * dup_toks / tot_toks))
print('tokens in repeated lines of 6 tokens or more: %d (%.1f%%)' % (sum(byd[b] for b in byd if b >= 6), 100.0 * sum(byd[b] for b in byd if b >= 6) / tot_toks))
print('repeated/all tokens by a line\'s tokens (20: 20 or more):', ' '.join('%d:%d/%d' % (b, byd[b], by[b]) for b in sorted(by)))
for s, c, k in reversed(sorted(((c - 1) * len(k.split(' ')), c, k) for k, c in seen.items() if c > 1)[-20:]): print('%6d tokens  %5d times  %s' % (s, c, k[:70]))
