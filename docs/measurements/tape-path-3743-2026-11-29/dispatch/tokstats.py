import re, sys, collections
src = open(sys.argv[1], 'rb').read().decode('latin-1')
tok_re = re.compile(r'''
 (?P<ws>\s+)
|(?P<id>[A-Za-z_]\w*)
|(?P<num>\.?\d(?:[eEpP][+-]|[\w.])*)
|(?P<str>"(?:\\.|[^"\\])*")
|(?P<chr>'(?:\\.|[^'\\])*')
|(?P<punct>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\#\#|[][(){}.&*+\-~!/%<>^|?:;=,\#])
''', re.X)
kw = set("auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool __extension__ __inline __attribute__ __restrict __asm__ __const __signed__ __volatile__ __inline__ __typeof__ _Noreturn __builtin_va_list".split())
toks = []
pos = 0
n = len(src)
while pos < n:
    m = tok_re.match(src, pos)
    if not m:
        print("bad at", pos, repr(src[pos:pos+30])); pos += 1; continue
    pos = m.end()
    k = m.lastgroup
    if k == 'ws': continue
    t = m.group()
    if k == 'id' and t in kw: k = 'kw'
    toks.append((k, t))
print("tokens", len(toks))
kc = collections.Counter(k for k, t in toks)
print(kc)
pc = collections.Counter(t for k, t in toks if k in ('punct', 'kw'))
tot = len(toks)
acc = 0
for t, c in pc.most_common(45):
    acc += c
    print(f"{t!r:14} {c:7d} {100*c/tot:5.2f}%")
ids = collections.Counter(t for k, t in toks if k == 'id')
print("distinct ids", len(ids), "id tokens", sum(ids.values()))
lens = collections.Counter(min(len(t), 40) for k, t in toks if k == 'id')
cum = 0
for L in sorted(lens):
    cum += lens[L]
    if L in (4, 8, 12, 15, 16, 20, 24, 31, 32, 40): print("len<=", L, f"{100*cum/sum(ids.values()):.1f}%")
# statement shapes: split at ; { } at paren depth 0
import pickle
pickle.dump(toks, open('toks.pkl', 'wb'))
