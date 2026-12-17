import re, sys
from collections import Counter, defaultdict
# Statement starts inside function bodies of a preprocessed C file (clang -E output), classified by their first
# token, and how well a predictor that knows the previous k statement-start classes guesses the next class
# (online: it predicts the class it has seen most often after the same k classes, then learns the real one).
# Same tokenizer and body rule as pairs.py. A statement starts after '{', '}' or ';' at parenthesis
# depth 0, and after 'else' and after the ')' that closes an if/for/while/switch header.
tok = re.compile(r'''[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|##|\S''')
TYPEKW = set("""auto char const double enum extern float inline int long register restrict short signed static struct
typedef union unsigned void volatile _Bool _Complex _Alignas _Atomic _Noreturn _Thread_local __attribute__
__inline __inline__ __restrict __restrict__ __extension__ __typeof__ typeof""".split())
STMTKW = set("break case continue default do else for goto if return switch while sizeof asm __asm__ _Static_assert".split())
toks = []
for line in open(sys.argv[1], errors="replace"):
    if line.lstrip().startswith('#'):
        continue
    toks.extend(tok.findall(line))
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
        bodies.append(toks[i:j + 1])
        i = j + 1
        continue
    if t == '{':
        depth += 1
    elif t == '}':
        depth -= 1
    i += 1
def cls(t):
    c = t[0]
    if t in STMTKW:
        return t
    if t in TYPEKW:
        return 'TYPE'
    if c.isalpha() or c == '_':
        return 'ID'
    if t in ('{', '}', ';'):
        return t
    return 'OTHER'
seqs = []
for b in bodies:
    seq = []
    pd = 0
    hdr = []  # parenthesis depth at which an if/for/while/switch header opened
    start = False
    for p in range(1, len(b)):
        t = b[p]
        if start:
            seq.append(cls(t))
            start = False
        if t == '(':
            if p > 0 and b[p - 1] in ('if', 'for', 'while', 'switch'):
                hdr.append(pd)
            pd += 1
        elif t == ')':
            pd -= 1
            if hdr and hdr[-1] == pd:
                hdr.pop()
                start = True
        elif pd == 0 and t in ('{', '}', ';', 'else'):
            start = True
    seqs.append(seq)
ns = sum(len(s) for s in seqs)
c = Counter(k for s in seqs for k in s)
print("function bodies %d, statement starts %d" % (len(bodies), ns))
print("classes:", ", ".join("%s %.1f%%" % (k, 100.0 * v / ns) for k, v in c.most_common(16)))
for ctx in (0, 1, 2, 3, 4, 6, 8):
    tab = defaultdict(Counter)
    miss = 0
    for s in seqs:
        for p in range(len(s)):
            key = tuple(s[max(0, p - ctx):p]) if ctx else ()
            cc = tab[key]
            guess = cc.most_common(1)[0][0] if cc else None
            if guess != s[p]:
                miss += 1
            cc[s[p]] += 1
    print("context %d classes: misses %6d (%.3f a statement start)" % (ctx, miss, miss / ns))
