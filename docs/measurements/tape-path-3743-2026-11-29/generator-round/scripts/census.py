import collections, sys
names = {}
for l in open('names.txt'):
    k, s = l.rstrip('\n').split(' ', 1); names[int(k)] = s.replace('<identifier>', 'i').replace('<int>', 'n')
kinds = open('kinds.bin', 'rb').read()
inv = {v: k for k, v in names.items()}
LB, RB, SEMI = inv['{'], inv['}'], inv[';']
LP, RP = inv['('], inv[')']
# function bodies: brace depth > 0 at file scope where the '{' follows ')'.
depth = 0; in_fn = False; fn_tokens = 0; file_tokens = 0
stmts = collections.Counter(); stmt_tokens = collections.Counter()
cur = []
paren = 0
i = 0; n = len(kinds)
while i < n:
    k = kinds[i]
    if depth == 0:
        if k == LB:
            in_fn = i > 0 and kinds[i - 1] == RP
            depth = 1; cur = []
            if in_fn: fn_tokens += 1
            else: file_tokens += 1
        else:
            file_tokens += 1
        i += 1; continue
    if not in_fn:
        file_tokens += 1
        if k == LB: depth += 1
        elif k == RB: depth -= 1
        i += 1; continue
    fn_tokens += 1
    if k == LP: paren += 1
    elif k == RP: paren -= 1
    if k == LB: depth += 1
    elif k == RB: depth -= 1
    cur.append(k)
    if paren == 0 and k in (SEMI, LB, RB):
        key = ' '.join(names[x] for x in cur)
        stmts[key] += 1; stmt_tokens[key] += len(cur)
        cur = []
    i += 1
print('tokens: %d in function bodies, %d at file scope' % (fn_tokens, file_tokens))
tot = sum(stmt_tokens.values()); nst = sum(stmts.values())
print('%d pieces (to a ; { or } outside parentheses), %d distinct' % (nst, len(stmts)))
acc = 0; acc_n = 0
ranked = sorted(stmt_tokens.items(), key=lambda kv: -kv[1])
marks = [16, 64, 256, 1024, 4096]
for r, (key, t) in enumerate(ranked, 1):
    acc += t; acc_n += stmts[key]
    if r in marks: print('top %d shapes: %.1f%% of body tokens, %.1f%% of pieces' % (r, 100.0 * acc / tot, 100.0 * acc_n / nst))
for key, t in ranked[:40]: print('%6d x %-3d %s' % (stmts[key], len(key.split(' ')), key[:110]))
