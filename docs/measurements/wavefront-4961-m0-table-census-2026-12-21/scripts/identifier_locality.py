import re, sys, statistics
src = open(sys.argv[1], encoding='latin-1').read()
tok_re = re.compile(r'''[A-Za-z_]\w*|\d[\w.]*(?:[eEpP][+-]\w*)?|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[^\s\w]''')
toks = tok_re.findall(src)
n = len(toks)
ids = {}
tid = [0] * n
depth = 0
items = []       # tokens per top-level item
start = 0
is_id = [False] * n
for i, t in enumerate(toks):
    c = t[0]
    if c.isalpha() or c == '_':
        is_id[i] = True
        tid[i] = ids.setdefault(t, len(ids) + 1)
    elif t == '{':
        depth += 1
    elif t == '}':
        depth -= 1
        if depth == 0:
            items.append(i + 1 - start); start = i + 1
    elif t == ';' and depth == 0:
        items.append(i + 1 - start); start = i + 1
print(f"tokens {n}  identifier tokens {sum(is_id)}  distinct identifiers {len(ids)}")
items.sort()
print(f"top-level items {len(items)}  median {items[len(items)//2]}  p99 {items[int(len(items)*0.99)]}  max {items[-1]}  over 49152: {sum(1 for x in items if x > 49152)}  over 16384: {sum(1 for x in items if x > 16384)}")
for W in (4096, 16384, 49152):
    seen = set(); last_win = {}
    rows = []
    for w, s in enumerate(range(0, n, W)):
        cur = set(tid[i] for i in range(s, min(n, s + W)) if is_id[i])
        idt = sum(1 for i in range(s, min(n, s + W)) if is_id[i])
        new = cur - seen
        imp = cur & seen
        cold = sum(1 for x in imp if w - last_win[x] > 1)
        for x in cur: last_win[x] = w
        seen |= cur
        rows.append((len(cur), len(new), len(imp), cold, idt))
    full = rows[:-1] if len(rows) > 1 else rows
    def col(k): return sorted(r[k] for r in full)
    def st(k):
        c = col(k); return f"min {c[0]} med {c[len(c)//2]} max {c[-1]}"
    tot_idt = sum(r[4] for r in rows); tot_cur = sum(r[0] for r in rows)
    print(f"W={W}: windows {len(rows)}  distinct/window {st(0)}  first-seen {st(1)}  imported {st(2)}  imported-not-in-previous-window {st(3)}  ident tokens served by window dictionary {100*(1-tot_cur/tot_idt):.1f}%")
