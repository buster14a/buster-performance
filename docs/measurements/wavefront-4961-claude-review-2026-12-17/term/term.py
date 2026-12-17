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


from collections import Counter, defaultdict
BIN = set('+ - * / % << >> < > <= >= == != & | ^ && ||'.split())
def is_assign(x): return x == '=' or (x.endswith('=') and x not in ('==', '<=', '>=', '!='))
nb = sum(len(b) for b in bodies)
cnt = Counter(); tests = 0
tabs = {k: defaultdict(Counter) for k in ('semi', 'semi_assign', 'paren', 'all')}
miss = Counter()
for b in bodies:
    open_stack = []   # positions of '(' and '['
    seg_start = 0     # start of the current clean segment: after ';' '{' '}' '(' ',' or the first '=' of a statement
    stmt_start = 0
    for p in range(len(b)):
        t = b[p]
        if t in (';', '{', '}'):
            stmt_start = seg_start = p + 1; open_stack = []
            continue
        if t in ('(', '['):
            open_stack.append(p); seg_start = p + 1; continue
        if t in (')', ']'):
            if open_stack: open_stack.pop()
            continue
        if t == ',':
            seg_start = p + 1; continue
        if t not in BIN:
            continue
        prev = b[p - 1] if p > 0 else ';'
        if t in ('-', '+', '*', '&') and (prev in BIN or prev in ('(', '[', ',', 'return', '?', ':', ';', '{', '}') or is_assign(prev)):
            continue
        tests += 1
        nxt = b[p + 1] if p + 1 < len(b) else ''
        nn = b[p + 2] if p + 2 < len(b) else ''
        seg = b[seg_start:p]
        clean = not any(x in BIN or x in ('(', '?', ':') or is_assign(x) for x in seg)
        # statement-level segment, allowing one leading assignment ("x = y + 1;" or "T x = y + 1;")
        st = b[stmt_start:p]
        k = next((i for i, x in enumerate(st) if is_assign(x)), None)
        st_tail = st[k + 1:] if k is not None else st
        st_clean = not any(x in BIN or x in ('(', '?', ':') or is_assign(x) for x in st_tail) and not open_stack
        ev = {}
        ev['semi'] = nxt == 'NUM' and nn == ';' and st_clean and k is None
        ev['semi_assign'] = nxt == 'NUM' and nn == ';' and st_clean
        ev['paren'] = nxt == 'NUM' and nn == ')' and clean and bool(open_stack) and b[open_stack[-1]] == '('
        ev['all'] = ev['semi_assign'] or ev['paren']
        ctx = tuple(b[max(0, p - 4):p + 1])
        for name, e in ev.items():
            if e: cnt[name] += 1
            c = tabs[name][ctx]
            g = c.most_common(1)[0][0] if c else False
            if g != e: miss[name] += 1
            c[e] += 1
print("binary operators (approx.) %d in %d body tokens" % (tests, nb))
for name in ('semi', 'semi_assign', 'paren', 'all'):
    print("%-12s accepted %6d  test misses (online, 4 kinds + operator) %6d" % (name, cnt[name], miss[name]))
