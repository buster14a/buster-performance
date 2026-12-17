import re, sys, math
from collections import Counter, defaultdict
# Token kinds inside function bodies of a preprocessed C file (clang -E output), and how well a
# predictor that knows only the previous k token kinds guesses the next kind (online: it predicts
# the follower it has seen most often after the same k kinds, then learns the real one).
tok = re.compile(r'''[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|##|\S''')
KW = set("""auto break case char const continue default do double else enum extern float for goto if inline int long
register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool
_Complex _Alignas _Alignof _Atomic _Generic _Noreturn _Static_assert _Thread_local __attribute__ __asm__ asm
__inline __inline__ __restrict __restrict__ __extension__ __typeof__ typeof __builtin_va_arg __volatile__""".split())
def kind(t):
    c = t[0]
    if c.isalpha() or c == '_':
        return t if t in KW else 'ID'
    if c.isdigit() or (c == '.' and len(t) > 1 and t[1].isdigit()):
        return 'NUM'
    if c == '"':
        return 'STR'
    if c == "'":
        return 'CHR'
    return t
toks = []
for line in open(sys.argv[1], errors="replace"):
    if line.lstrip().startswith('#'):
        continue
    toks.extend(tok.findall(line))
# function bodies: a '{' at depth 0 right after ')'
bodies = []
depth = 0
i = 0
n = len(toks)
paren = 0
while i < n:
    t = toks[i]
    if t == '(':
        paren += 1
    elif t == ')':
        paren -= 1
    if t == '{' and depth == 0 and paren == 0 and i > 0 and toks[i - 1] == ')':
        d = 0
        j = i
        while j < n:
            if toks[j] == '{':
                d += 1
            elif toks[j] == '}':
                d -= 1
                if d == 0:
                    break
            j += 1
        bodies.append([kind(x) for x in toks[i:j + 1]])
        i = j + 1
        continue
    if t == '{':
        depth += 1
    elif t == '}':
        depth -= 1
    i += 1
nb = sum(len(b) for b in bodies)
print("tokens %d, function bodies %d, body tokens %d" % (n, len(bodies), nb))
kinds = Counter(k for b in bodies for k in b)
print("body token kinds:", ", ".join("%s %.1f%%" % (k, 100.0 * v / nb) for k, v in kinds.most_common(14)))
fol = Counter()
for b in bodies:
    for a, c in zip(b, b[1:]):
        if a == 'ID':
            fol[c] += 1
nid = sum(fol.values())
H = -sum(v / nid * math.log2(v / nid) for v in fol.values())
print("identifiers followed by a token: %d; follower entropy %.2f bits" % (nid, H))
acc = 0
for k, v in fol.most_common(12):
    acc += v
    print("  ID %-4s %6d %5.1f%%  cumulative %5.1f%%" % (k, v, 100.0 * v / nid, 100.0 * acc / nid))
for ctx in (0, 1, 2, 3, 4, 6, 8):
    tab = defaultdict(Counter)
    miss_all = 0
    miss_id = 0
    cnt_all = 0
    for b in bodies:
        for p in range(1, len(b)):
            key = tuple(b[max(0, p - ctx):p]) if ctx else ()
            c = tab[key]
            guess = c.most_common(1)[0][0] if c else None
            if guess != b[p]:
                miss_all += 1
                if b[p - 1] == 'ID':
                    miss_id += 1
            c[b[p]] += 1
            cnt_all += 1
    print("context %d kinds: next-kind misses %7d (%.3f a body token), after an identifier %6d (%.1f%% of followers)"
          % (ctx, miss_all, miss_all / nb, miss_id, 100.0 * miss_id / nid))
